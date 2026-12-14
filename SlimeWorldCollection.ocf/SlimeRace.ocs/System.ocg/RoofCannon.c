#appendto Cannon

local next_shot, tracking, zone, speed_ninths, delay_factor;

public func MountOnRoof(int section, int speed)
{
	zone = section;
	speed_ninths = speed;
	delay_factor = 1;
	if (section == 1) delay_factor = 2;
	SetAction("Idle");
	SetCategory(C4D_StaticBack);
	SetObjDrawTransform(1000, 0, 0, 0, -1000, 0);
	next_shot = FrameCounter() + delay_factor * RandomX(36, 72);
	AddTimer("TrackRunner", 2);
}

private func TrackRunner()
{
	var runner;
	for (var crew in FindObjects(Find_OCF(OCF_CrewMember), Find_NoContainer(), Sort_Distance()))
	{
		// Later cannons must not fire back into earlier sections.
		if (crew->GetX() / (LandscapeWidth() / 3) != zone) continue;
		if (!crew->GetAlive() || FrameCounter() < crew.race_safe_until) continue;
		if (GetPlayerType(crew->GetOwner()) != C4PT_User) continue;
		runner = crew;
		break;
	}
	if (!runner)
	{
		tracking = false;
		return;
	}
	// Stagger the first volley when spawn protection expires.
	if (!tracking) next_shot = Max(next_shot, FrameCounter() + delay_factor * Random(54));
	tracking = true;

	// Predict in hundredths of a pixel. Gravity is applied after each step.
	var dx = runner->GetX() - GetX(), dy = runner->GetY() - GetY();
	var t = BoundBy(Distance(dx, dy) / 9, 20, 36);
	// Lead for the longer travel time of the slower rockets.
	var vx = dx * 100 / t + runner->GetXDir(100) * 9 / speed_ninths;
	var vy = dy * 100 / t + runner->GetYDir(100) * 9 / speed_ninths - GetGravity() * (t - 1) / 2;
	// The inverted barrel cannot fire through the ceiling.
	if (vy <= 0) return;
	var angle = Angle(0, 0, vx, -vy);
	if (vx < 0) TurnCannon(DIR_Left, true);
	else TurnCannon(DIR_Right, true);
	SetCannonAngle(angle * 1000);
	if (FrameCounter() < next_shot) return;

	var mx = Sin(angle, 16), my = Max(10, Cos(angle, 16));
	// A rotated Boompack extends up to 11 pixels from its center.
	// Wait for a clear muzzle if terrain or a player-built wall blocks it.
	var x = GetX() + mx, y = GetY() + my;
	for (var row = y - 11; row <= y + 11; ++row)
		if (!PathFree(x - 11, row, x + 11, row)) return;

	var shot = CreateObject(Boompack, mx, my);
	if (!shot) return;
	shot->SetDirectionDeviation(3);
	shot->Launch(180 - angle, nil, this);
	shot.race_speed = speed_ninths;
	shot->SetXDir((vx - mx * 100 / t + RandomX(-26, 26)) * speed_ninths / 9, 100);
	shot->SetYDir((vy - my * 100 / t + RandomX(-18, 18)) * speed_ninths / 9, 100);
	CreateParticle("Flash", mx, my, 0, 0, 6, Particles_Flash());
	Sound("Fire::Blast3");
	next_shot = FrameCounter() + delay_factor * (72 + Random(19));
}
