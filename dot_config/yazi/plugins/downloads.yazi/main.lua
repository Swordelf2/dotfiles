--- @sync entry

local M = {}

function M:finish()
	if not self.pending then return end
	local tab = cx.active
	if tab.id.value ~= self.pending or tostring(tab.current.cwd) ~= self.target then
		self.pending = nil
		return
	end

	local loaded, err = tab.current.stage()
	if not loaded then return end
	self.pending = nil
	if err then return end

	ya.emit("sort", { "mtime", reverse = false, dir_first = true })
	ya.emit("arrow", { "bot" })
end

function M:setup()
	self.target = os.getenv("HOME") .. "/Downloads"
	ps.sub("load", function(body)
		if body.tab == self.pending and tostring(body.url) == self.target then
			self:finish()
		end
	end)
	ps.sub("cd", function() self:finish() end)
	ps.sub("tab", function() self.pending = nil end)
end

function M:entry()
	self.pending = cx.active.id.value
	if tostring(cx.active.current.cwd) == self.target then
		self:finish()
	else
		ya.emit("cd", { Url(self.target) })
	end
end

return M
