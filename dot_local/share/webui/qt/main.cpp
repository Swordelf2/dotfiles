#include <QApplication>
#include <QCommandLineParser>
#include <QContextMenuEvent>
#include <QCryptographicHash>
#include <QDir>
#include <QLabel>
#include <QLockFile>
#include <QPushButton>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QTextStream>
#include <QVBoxLayout>
#include <QWebEngineFullScreenRequest>
#include <QWebEngineLoadingInfo>
#include <QWebEnginePage>
#include <QWebEnginePermission>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineView>
#include <memory>

struct Options {
    QString title;
    int width;
    int height;
};

class Window;

class View : public QWebEngineView {
public:
    View(QWebEngineProfile *profile, const Options &options, QWidget *parent)
        : QWebEngineView(parent), profile(profile), options(options) {
        setPage(new QWebEnginePage(profile, this));
    }
protected:
    void contextMenuEvent(QContextMenuEvent *event) override {
        // DOM events have already reached the page. Hide only the native menu.
        event->accept();
    }
    QWebEngineView *createWindow(QWebEnginePage::WebWindowType) override;
private:
    QWebEngineProfile *profile;
    Options options;
};

class Window : public QStackedWidget {
public:
    View *view;
    Window(QWebEngineProfile *profile, const Options &options) : options(options) {
        setAttribute(Qt::WA_DeleteOnClose);
        resize(options.width, options.height);
        setWindowTitle(options.title.isEmpty() ? "WebUI" : options.title);
        view = new View(profile, options, this);
        addWidget(view);
        auto *failure = new QWidget(this);
        auto *layout = new QVBoxLayout(failure);
        auto *message = new QLabel(failure);
        message->setTextFormat(Qt::PlainText);
        message->setWordWrap(true);
        message->setTextInteractionFlags(Qt::TextSelectableByMouse);
        auto *retry = new QPushButton("Retry", failure);
        layout->addStretch();
        layout->addWidget(message);
        layout->addWidget(retry, 0, Qt::AlignHCenter);
        layout->addStretch();
        addWidget(failure);
        connect(retry, &QPushButton::clicked, this, [this] { view->load(failedUrl); });
        connect(view, &QWebEngineView::titleChanged, this, [this](const QString &title) {
            setWindowTitle(this->options.title.isEmpty() ? title : this->options.title);
        });
        connect(view->page(), &QWebEnginePage::loadingChanged, this,
                [this, failure, message, retry](const QWebEngineLoadingInfo &info) {
            if (info.status() == QWebEngineLoadingInfo::LoadStartedStatus) {
                setCurrentWidget(view);
            } else if (info.status() == QWebEngineLoadingInfo::LoadFailedStatus
                       && !info.isDownload()
                       && info.errorDomain() != QWebEngineLoadingInfo::HttpStatusCodeDomain) {
                failedUrl = info.url();
                message->setText("Could not load " + failedUrl.toDisplayString()
                                 + "\n\n" + info.errorString()
                                 + "\n\nCheck that the service is running, then retry.");
                setCurrentWidget(failure);
                retry->setFocus();
            }
        });
        view->settings()->setAttribute(QWebEngineSettings::FullScreenSupportEnabled, true);
        connect(view->page(), &QWebEnginePage::fullScreenRequested, this,
                [this](QWebEngineFullScreenRequest request) {
            if (request.toggleOn()) showFullScreen();
            else showNormal();
            request.accept();
        });
        connect(view->page(), &QWebEnginePage::windowCloseRequested, this, &Window::close);
        connect(view->page(), &QWebEnginePage::permissionRequested, this,
                [](QWebEnginePermission permission) { permission.deny(); });
        connect(view->page(), &QWebEnginePage::renderProcessTerminated, this,
                [this, failure, message](QWebEnginePage::RenderProcessTerminationStatus, int code) {
            failedUrl = view->url();
            message->setText(QString("The page renderer stopped (code %1). Retry to reload.").arg(code));
            setCurrentWidget(failure);
        });
    }
private:
    Options options;
    QUrl failedUrl;
};

QWebEngineView *View::createWindow(QWebEnginePage::WebWindowType) {
    auto *window = new Window(profile, options);
    window->show();
    return window->view;
}

QString xdgPath(const char *variable, const QString &fallback) {
    const auto value = qEnvironmentVariable(variable);
    return value.isEmpty() ? QDir::homePath() + fallback : value;
}

int main(int argc, char **argv) {
    QCommandLineParser parser;
    parser.setApplicationDescription("Open an existing HTTP service in an independent Qt WebEngine window.");
    parser.addOption({{"h", "help"}, "Show help."});
    parser.addOption({"name", "App/profile name: letters, digits, hyphens.", "name"});
    parser.addOption({"title", "Fixed title instead of the page title.", "title"});
    parser.addOption({"width", "Initial window width.", "pixels", "1200"});
    parser.addOption({"height", "Initial window height.", "pixels", "800"});
    parser.addOption({"ephemeral", "Do not persist browsing data."});
    parser.addOption({"disable-gpu", "Disable Chromium GPU acceleration for comparison."});
    parser.addPositionalArgument("url", "URL of an already running service.");
    QStringList arguments{"webui"};
    for (int i = 1; i < argc; ++i) arguments << QString::fromLocal8Bit(argv[i]);
    const auto error = [](const QString &text) {
        QTextStream(stderr) << "webui: " << text << '\n';
        return 1;
    };
    if (!parser.parse(arguments)) return error(parser.errorText());
    if (parser.isSet("help")) {
        QTextStream(stdout) << parser.helpText();
        return 0;
    }
    if (parser.positionalArguments().size() != 1) return error("expected one HTTP/HTTPS URL; see --help");
    const auto url = QUrl(parser.positionalArguments().first(), QUrl::StrictMode);
    if (!url.isValid() || url.host().isEmpty() || (url.scheme() != "http" && url.scheme() != "https")
        || !url.userInfo().isEmpty()) return error("expected an HTTP/HTTPS URL without credentials");
    const auto origin = url.scheme() + "://" + url.host() + ":"
                        + QString::number(url.port(url.scheme() == "https" ? 443 : 80));
    const auto name = parser.isSet("name") ? parser.value("name")
        : "site-" + QString::fromLatin1(QCryptographicHash::hash(origin.toUtf8(), QCryptographicHash::Sha256).toHex().left(12));
    if (!QRegularExpression("^[a-zA-Z][a-zA-Z0-9-]{0,63}$").match(name).hasMatch())
        return error("--name must start with a letter and contain up to 64 letters, digits or hyphens");
    bool widthOk, heightOk;
    const int width = parser.value("width").toInt(&widthOk);
    const int height = parser.value("height").toInt(&heightOk);
    if (!widthOk || !heightOk || width <= 0 || height <= 0) return error("dimensions must be positive integers");
    if (parser.isSet("disable-gpu"))
        qputenv("QTWEBENGINE_CHROMIUM_FLAGS", qgetenv("QTWEBENGINE_CHROMIUM_FLAGS") + " --disable-gpu");
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM") && qEnvironmentVariableIsSet("WAYLAND_DISPLAY"))
        qputenv("QT_QPA_PLATFORM", "wayland");
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    // No invocation forwarding or detaching: this process owns the native windows.
    char *qtArgv[] = {argv[0], nullptr};
    int qtArgc = 1;
    QApplication app(qtArgc, qtArgv);
    auto appId = "local.webui." + name;
    appId.replace('-', '_');
    app.setApplicationName(appId);
    app.setDesktopFileName(appId);

    // Keep Chromium profiles separate from the GTK launcher's WebKit data.
    const auto data = xdgPath("XDG_DATA_HOME", "/.local/share") + "/webui/qt/" + name;
    const auto cache = xdgPath("XDG_CACHE_HOME", "/.cache") + "/webui/qt/" + name;
    std::unique_ptr<QLockFile> lock;
    bool ephemeral = parser.isSet("ephemeral");
    if (!ephemeral) {
        if (!QDir().mkpath(data) || !QDir().mkpath(cache)) return error("could not create profile directories");
        lock = std::make_unique<QLockFile>(data + "/launcher.lock");
        if (!lock->tryLock(0)) {
            if (lock->error() != QLockFile::LockFailedError) return error("could not lock the profile");
            QTextStream(stderr) << "webui: profile is in use; opening an ephemeral session. "
                                   "Use another --name for separate persistent storage.\n";
            ephemeral = true;
        }
    }
    // Windows/pages must be destroyed before their profile.
    auto profile = ephemeral ? std::make_unique<QWebEngineProfile>()
                             : std::make_unique<QWebEngineProfile>(name);
    if (!ephemeral) {
        profile->setPersistentStoragePath(data);
        profile->setCachePath(cache);
        profile->setPersistentCookiesPolicy(QWebEngineProfile::AllowPersistentCookies);
    }
    const Options options{parser.value("title"), width, height};
    auto *window = new Window(profile.get(), options);
    window->show();
    window->view->load(url);
    const int result = app.exec();
    for (auto *widget : QApplication::topLevelWidgets()) delete widget;
    return result;
}
