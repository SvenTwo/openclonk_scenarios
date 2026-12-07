global func RidgeSlimeOnImpact(object obj, int material, int vertex, int x, int y, int direction, int xdir, int ydir)
{
	if (!(direction & CNAT_Bottom) || !(obj->GetCategory() & (C4D_Object | C4D_Living))) return;
	if (obj->~IsArrow() || obj->~IsExplosive() || obj->GetProcedure() == "DIG") return;
	if (obj.ridge_bounce_frame == FrameCounter()) return;

	var crew = obj->GetOCF() & OCF_CrewMember;
	var min_speed = 150;
	if (crew) min_speed = 250;
	if (ydir < min_speed) return;

	var speed = Min(ydir * 3 / 4, 600);
	var forward_speed;
	if (crew)
	{
		var player = obj->GetController();
		if (GetPlayerControlState(player, CON_Down))
			speed = Min(ydir / 2, 400);
		else if (GetPlayerControlState(player, CON_Up))
		{
			speed = ydir * 5 / 4;
			var zoom = GetScenarioVal("MapZoom", "Landscape");
			for (var i = 0; i < GetLength(ridge_pads) - 1; ++i)
			{
				var pad = ridge_pads[i], next_pad = ridge_pads[i + 1];
				// Slime ball splats can raise the surface above the original deck.
				if (Abs(x - pad[0] * zoom) >= 22 * zoom || Abs(y - pad[1] * zoom) > 24) continue;
				var rise = (pad[1] - next_pad[1]) * zoom;
				var gravity = GetGravity();
				speed = Max(speed, Sqrt(200 * gravity * (Max(rise, 0) + 112)));
				if (GetPlayerControlState(player, CON_Right))
				{
					// Aim for the middle of the next deck as the rebound comes down.
					var flight_frames = (speed + Sqrt(speed * speed - 200 * gravity * rise)) / gravity;
					forward_speed = 100 * (next_pad[0] * zoom - obj->GetX()) / flight_frames;
				}
				break;
			}
		}
	}
	if (obj->GetYDir(100) > -speed)
	{
		if (crew && !obj->SetAction("Jump")) return;
		obj->SetYDir(-speed, 100);
		if (forward_speed) obj->SetXDir(forward_speed, 100);
	}
	obj.ridge_bounce_frame = FrameCounter();
	obj->Sound("Slime::SlimeBounce24", {volume = BoundBy(ydir / 8, 28, 75)});
}
