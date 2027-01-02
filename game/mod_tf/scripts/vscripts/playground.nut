function TrampolineThink()
{
	local player = GetListenServerHost()
	local velocity = player.GetAbsVelocity()
	local boostCount = 1200

	if (player.GetFlags() & 1) // 1 = "on ground"
	{
		player.SetAbsVelocity(Vector(velocity.x, velocity.y, boostCount))
	}

	return 0.05 // looping every 0.05 seconds
}

AddThinkToEnt(GetListenServerHost(), "TrampolineThink")