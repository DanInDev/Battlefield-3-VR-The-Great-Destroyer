-- The headset's "Copy of you" button (the VR mod's settings panel, src/copybutton.h): asked for on 127.0.0.1 twice a second (GET /copy: "copy <seq> <how>
-- <metres> <fire>", how 0 off, 1 face to face, 2 side by side). A new seq goes to the server; what the server says comes back as GET /copy/state/<n>.
local C = { due = 0, asking = false, seq = nil, sent = 0, url = nil }

function C.Update(deltaTime, poseUrl)
	C.url = poseUrl
	C.due = C.due - deltaTime
	if C.due > 0 or C.asking then
		return
	end
	C.asking, C.due = true, 0.5
	Net:GetHTTPAsync((string.gsub(poseUrl, '/pose$', '/copy')), function(response)
		C.asking = false
		local seq, how, metres, fire = string.match(response ~= nil and response.status == 200 and response.body or '', '^copy (%d+) (%d+) (%d+) (%d)$')
		if seq == nil then
			C.due = 5 -- (no VR mod here, or one without the button)
			return
		end
		seq = tonumber(seq)
		if C.seq == nil then
			NetEvents:Send('bfvr:sync:copyask') -- (just joined: what the button should show; a click made on another server isn't sent)
		elseif seq ~= C.seq then
			C.sent = C.sent + 1
			NetEvents:Send('bfvr:sync:copy', tonumber(how), tonumber(metres), fire == '1')
		end
		C.seq = seq
	end)
end

NetEvents:Subscribe('bfvr:sync:copystate', function(state)
	if C.url ~= nil and type(state) == 'number' then
		Net:GetHTTPAsync((string.gsub(C.url, '/pose$', '/copy/state/' .. math.floor(state))), function(response) end)
	end
end)

return C
