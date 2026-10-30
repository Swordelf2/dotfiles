local rpc = require("./rpc.luau")
local pending = false

local function speed(bytes)
	local value = tonumber(bytes) or 0
	if value >= 1000000 then
		return string.format("%.1f MB/s", value / 1000000)
	elseif value >= 1000 then
		return string.format("%.0f KB/s", value / 1000)
	end
	return string.format("%.0f B/s", value)
end

local function render(text)
	local container = barWidget.isVertical() and ui.column or ui.row
	barWidget.render(container({ gap = 6, align = "center" }, {
		ui.glyph({ name = "download" }),
		ui.label({ text = text }),
	}))
end

local function progress(active, waiting)
	local total = 0
	local completed = 0
	for _, items in ipairs({ active, waiting }) do
		for _, item in ipairs(items) do
			local length = tonumber(item.totalLength) or 0
			if length <= 0 then
				return "?%"
			end
			total = total + length
			completed = completed + math.clamp(tonumber(item.completedLength) or 0, 0, length)
		end
	end
	if total == 0 then
		return nil
	end
	return string.format("%.0f%%", completed / total * 100)
end

render("…")
noctalia.setUpdateInterval(2000)

function update()
	if pending then
		return
	end

	pending = true
	local function fail()
		pending = false
		render("!")
	end

	rpc.call("aria2.getGlobalStat", {}, function(result, err)
		if err then
			fail()
			return
		end

		local function finish(active, waiting)
			pending = false
			local percent = progress(active, waiting)
			local text = speed(result.downloadSpeed)
			if percent then
				text = text .. " · " .. percent
			end
			render(text)
		end

		local keys = { "totalLength", "completedLength" }
		rpc.call("aria2.tellActive", { keys }, function(active, activeError)
			if activeError then fail(); return end
			local waitingCount = tonumber(result.numWaiting) or 0
			if waitingCount == 0 then
				finish(active or {}, {})
				return
			end
			rpc.call("aria2.tellWaiting", { 0, waitingCount, keys }, function(waiting, waitingError)
				if waitingError then fail(); return end
				finish(active or {}, waiting or {})
			end)
		end)
	end)
end

function onClick()
	noctalia.togglePanel("swordelf/aria2:downloads")
end

update()
