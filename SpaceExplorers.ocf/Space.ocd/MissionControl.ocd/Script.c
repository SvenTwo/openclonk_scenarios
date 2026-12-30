// One shared manifest and countdown for the whole crew.
// Each supply specifies an item, the size of one shipment and the initial quantity.
local mission;
local supplies, ocean, selection, panel, countdown;
local draft, craft, counter;
local intro, caption, report, objective, headline;
local capacities = [1200, 650, 900, 1200];
local Name = "Mission Control";

public func Prepare(bool water, array cargo, proplist briefing)
{
	this.Visibility = VIS_None;
	FlightMusic();
	ocean = water;
	if (ocean) SetGraphics("Pelagos");
	AddTimer(this.RotatePreview, 1);
	supplies = cargo;
	selection = 0;
	if (ocean) selection = 2;
	mission = briefing;
	if (mission)
	{
		SetGraphics(mission.graphics);
		selection = mission.selection;
	}
}

public func FlightMusic()
{
	SetPlayList({PlayList = "QuietOrbit.ogg", MusicBreakChance = 0}, nil, true, 2500);
}

// Rotate the picture only. The GUI keeps the same object through cargo edits.
private func RotatePreview()
{
	// One turn in 30 seconds. Use thirds of a degree to keep each frame moving.
	var angle = FrameCounter() % 1080;
	var c = Cos(angle, 1000, 3), sn = Sin(angle, 1000, 3);
	var spin = [c, 0, sn, 0, 0, 1000, 0, 0, -sn, 0, c, 0];
	// Incline the polar axis toward the camera so the near ice cap clears the horizon.
	if (ocean) spin = Trans_Mul(Trans_Rotate(-30, 1, 0, 0), spin);
	this.PictureTransformation = Trans_Mul(Trans_Scale(1260), Trans_Rotate(-16, 0, 0, 1), spin);
}

public func WaitForLaunch(object crew)
{
	crew->Enter(this);
	if (countdown)
		MissionCamera->Orbit(craft, 116 - countdown, 72);
	else if (!panel)
	{
		BeginBriefing();
		Display();
	}
}

public func ContainedDown() { return true; }

public func IsInteractable(object crew)
{
	return crew && crew->Contained() == this && panel && !caption && !draft && !countdown;
}

public func GetInteractionMetaInfo(object crew)
{
	return {Description = "Launch", IconID = Icon_Enter};
}

public func Interact(object crew)
{
	if (!IsInteractable(crew)) return false;
	Launch();
	return true;
}

private func Mass(array cargo)
{
	var mass = 0;
	for (var entry in cargo) mass += entry[0]->GetDefMass() * entry[2];
	return mass;
}

private func Box(int x, int y, int right, int bottom, int color)
{
	return {Left = Format("%d%%", x), Top = Format("%d%%", y), Right = Format("%d%%", right),
	        Bottom = Format("%d%%", bottom), BackgroundColor = color, Style = GUI_IgnoreMouse};
}

private func Label(int x, int y, int right, int bottom, string caption, bool center)
{
	var field = Box(x, y, right, bottom, 0);
	field.Text = caption;
	field.Style |= GUI_TextVCenter;
	if (center) field.Style |= GUI_TextHCenter;
	field.Priority = 2;
	return field;
}

private func Button(proplist box, string callback, int data, int hover)
{
	box.Style = 0;
	box.BackgroundColor = {Std = box.BackgroundColor, Hover = hover};
	box.OnMouseIn = GuiAction_SetTag("Hover");
	box.OnMouseOut = GuiAction_SetTag("Std");
	box.OnClick = GuiAction_Call(this, callback, data);
	return box;
}

private func Craft(int i)
{
	var x = 3 + 24 * i, color = 0xff182e44;
	if (i == draft.craft) color = 0xff15525c;
	var card = Button(Box(x, 32, x + 22, 51, color), "SelectCraft", i, 0xff25445b);
	card.preview = Box(2, 6, 44, 94, 0);
	card.preview.Symbol = LunarLander;
	if (!i) card.preview.Symbol = ShuttleIcon;
	if (i == 3) card.preview.Symbol = SpaceBase;
	if (i == 1) card.preview.GraphicsName = "V1";
	card.title = Label(46, 10, 99, 42, ["Shuttle", "Lander V1", "Lander V2", "Base"][i]);
	card.mode = Label(46, 38, 99, 64, Format("<c 9addec>%s</c>", ["Assisted", "Manual", "Manual", "On site"][i]));
	card.limit = Label(46, 64, 99, 90, Format("%d kg", capacities[i]));
	if (i == draft.craft) card.edge = Box(0, 96, 100, 100, 0xff4affe2);
	return card;
}

private func Slot(int i, int pos, bool packed)
{
	var entry = draft.cargo[i], item = entry[0];
	var x = pos % 6 * 17, y = pos / 6 * 52;
	var amount = entry[1], action = "Add", delta = i + 1;
	if (packed)
	{
		amount = entry[2];
		action = "Remove";
		delta = -delta;
	}
	var slot = Button(Box(x, y, x + 15, y + 48, 0xff193149), "Change", delta, 0xff306079);
	slot.Tooltip = Format("%s %dx %s (%d kg)", action, entry[1], item->GetName(), entry[1] * item->GetDefMass());
	if (!packed && Mass(draft.cargo) + entry[1] * item->GetDefMass() > capacities[draft.craft])
	{
		slot.Tooltip = Format("Not enough room for %dx %s (%d kg)", entry[1], item->GetName(), entry[1] * item->GetDefMass());
		slot.BackgroundColor = {Std = 0xff342830, Hover = 0xff663535};
	}
	slot.icon = Box(7, 4, 84, 83, 0);
	slot.icon.Symbol = item;
	slot.count = Label(48, 57, 100, 100, Format("%d", amount), true);
	slot.count.BackgroundColor = 0xdf071623;
	return slot;
}

private func SupplyHint()
{
	if (ocean)
		for (var entry in draft.cargo)
			if (!entry[2] && (entry[0].BridgeMaterial || GetIndexOf([Hammer, Wood, Metal, Pipe], entry[0]) >= 0))
				return Format("<c ffaa75>Recommended for capture: %s</c>", entry[0]->GetName());
	return "<c 9ab7cd>Click a stack to load or unload one batch.</c>";
}

private func DisplayConfiguration(proplist frame)
{
	frame.globe = Box(77, 2, 98, 30, 0);
	frame.globe.Symbol = this;
	frame.title = Label(3, 9, 76, 16, "Customize Lander");
	frame.goal = Label(3, 16, 76, 24, "Choose a craft or a surface base, then load your supplies.");
	frame.choose = Label(3, 26, 70, 32, "<c 60ebdf>01    SELECT START</c>");
	for (var i = 0; i < GetLength(capacities); ++i) frame[Format("craft%d", i)] = Craft(i);
	frame.stock = Label(3, 52, 47, 59, "<c 60ebdf>02    SUPPLIES</c>     + Load");
	frame.hold = Label(50, 52, 95, 59, "<c 60ebdf>03    CARGO</c>     - Unload");
	frame.store = Box(3, 59, 47, 84, 0);
	frame.loaded = Box(50, 59, 92, 84, 0xff102439);
	frame.store.Style = frame.loaded.Style = 0;
	var pos = 0;
	for (var i = 0; i < GetLength(draft.cargo); ++i)
	{
		var key = Format("slot%d", i);
		frame.store[key] = Slot(i, i, false);
		if (draft.cargo[i][2]) frame.loaded[key] = Slot(i, pos++, true);
	}

	var mass = Mass(draft.cargo), limit = capacities[draft.craft];
	frame.gauge = Box(94, 59, 97, 84, 0xff20354b);
	for (var i = 0; i < 10 && i * limit < mass * 10; ++i)
	{
		var color = RGB(54 + Min(201, i * 32), 223 - Max(0, i - 4) * 33, 136 - i * 7);
		frame.gauge[Format("step%d", i)] = Box(0, 91 - i * 10, 100, 100 - i * 10, color);
	}
	frame.weight = Label(47, 86, 67, 98, Format("%d / %d kg", mass, limit), true);
	frame.cancel = Button(Box(68, 87, 81, 97, 0xff233d56), "Cancel", 0, 0xff306079);
	frame.cancel.text = Label(0, 0, 100, 100, "Cancel", true);
	frame.ok = Box(82, 87, 97, 97, 0xff087765);
	var note = SupplyHint();
	if (mass <= limit) Button(frame.ok, "Confirm", 0, 0xff10977a);
	else
	{
		frame.ok.BackgroundColor = 0xff354153;
		note = Format("<c ffaa75>Unload %d kg or select more capacity.</c>", mass - limit);
	}
	frame.ok.text = Label(0, 0, 100, 100, "OK", true);
	frame.note = Label(3, 86, 47, 98, note);
}

// Advance one printable character per step. A paragraph break gets a longer pause.
private func TypeLetter(proplist line, int interval)
{
	if (line.wait > 0)
	{
		--line.wait;
		return false;
	}
	var ch = GetChar(line.text, line.index++);
	line.shown = Format("%s%c", line.shown, ch);
	line.wait = interval - 1;
	if (ch == GetChar("|")) line.wait += 12;
	else if (ch != GetChar(" ")) Sound("UI::Tick", {global = true, volume = 14, pitch = 95});
	return true;
}

private func NewLine(string text)
{
	return {text = text, shown = "", index = 0, wait = 0};
}

private func BeginBriefing()
{
	var name = "Asteroid mining";
	headline = "07    /    Asteroid mining";
	report = "A survey probe caught a flash of red on a small asteroid orbiting Jupiter. The rock looks barren from here, but the scanner picked up more glints deep below the surface.";
	objective = "Find the ruby deposits. Watch your footing out there. One good jump could take you a long way.";
	if (ocean)
	{
		name = "Pelagios V";
		headline = "08    /    Pelagios V";
		report = "Our probe picked up signs of life beneath the ice of Pelagios V. We still do not know what lives there. The last transmission ended with a series of small explosions.";
		objective = "Bring home one living specimen. Approach with care.";
	}
	if (mission)
	{
		name = mission.name;
		headline = mission.headline;
		report = mission.report;
		objective = mission.objective;
	}
	caption = CreateObject(MissionTitle);
	caption.Visibility = VIS_None;
	if (ocean) caption->SetGraphics("Pelagos");
	if (mission) caption->SetGraphics(mission.caption ?? mission.graphics);
	caption->SetClrModulation(0);
	intro = {name = NewLine(name), time = 0};
	AddTimer(this.AnimateBriefing, 1);
}

private func AnimateBriefing()
{
	if (++intro.time <= 18) return;
	if (caption)
	{
		var name = intro.name;
		if (name.index < GetLength(name.text))
		{
			if (TypeLetter(name, 3))
			{
				caption->SetPicture(0, 128 * (name.index - 1), 768, 128);
				caption->SetClrModulation(0xffffffff);
			}
			return;
		}
		// Hold the completed title, then ease the globe into its corner in half a second.
		if (++intro.hold <= 24) return;
		var phase = 500 - Cos((intro.hold - 24) * 10, 500);
		caption->SetClrModulation(RGBa(255, 255, 255, 255 - phase * 255 / 1000));
		GuiUpdate({frame = {globe = {
			Left = ToPercentString(5000 + 50 * phase, 1000),
			Right = ToPercentString(95000 + 2 * phase, 1000),
			Top = ToPercentString(5000 + 6 * phase, 1000),
			Bottom = ToPercentString(95000 - 19 * phase, 1000)
		}}}, panel);
		if (phase == 1000)
		{
			caption->RemoveObject();
			intro.body = NewLine(Format("%s|%s", report, objective));
			Display();
		}
		return;
	}
	var line = intro.body;
	if (!TypeLetter(line, 1)) return;
	if (line.index <= GetLength(report))
		GuiUpdate({frame = {report = {Text = line.shown}}}, panel);
	else if (line.index == GetLength(report) + 1)
		line.shown = "";
	else
		GuiUpdate({frame = {objective = {Text = Format("<c fdc384>%s</c>", line.shown)}}}, panel);
	if (line.index == GetLength(line.text)) EndBriefing();
}

private func EndBriefing()
{
	if (!intro) return;
	RemoveTimer(this.AnimateBriefing);
	if (caption) caption->RemoveObject();
	intro = nil;
}

private func DisplayBriefing(proplist frame)
{
	if (caption)
	{
		frame.globe = Box(5, 5, 95, 95, 0);
		frame.caption = Box(12, 39, 88, 61, 0);
		frame.caption.Symbol = caption;
		frame.caption.Priority = 2;
	}
	else
	{
		frame.globe = Box(55, 11, 97, 76, 0);
		frame.title = Label(5, 19, 55, 27, Format("<c 60ebdf>%s</c>", headline));
		frame.report = Label(5, 29, 53, 54, report);
		frame.objective = Label(5, 55, 53, 73, Format("<c fdc384>%s</c>", objective));
		frame.report.Style = frame.objective.Style = GUI_IgnoreMouse;
		if (intro) frame.report.Text = frame.objective.Text = "";
	}
	frame.globe.Symbol = this;
	if (caption) return;
	frame.launch = Button(Box(5, 78, 62, 94, 0xff087765), "Launch", 0, 0xff10977a);
	frame.launch.Priority = 3;
	frame.launch.text = Label(0, 0, 100, 100, "L A U N C H", true);
	if (mission && mission.fixed)
	{
		frame.launch.Right = "95%";
		return;
	}
	frame.customize = Button(Box(65, 80, 95, 92, 0xff203c56), "Customize", 0, 0xff306079);
	frame.customize.text = Label(0, 0, 100, 100, "Customize Lander", true);
}

private func NewPanel()
{
	var menu = Box(0, 0, 100, 100, 0xa0000810);
	menu.Style = GUI_Multiple;
	menu.Priority = 1000;
	var frame = Box(5, 4, 95, 96, 0xff0b192a);
	frame.Style = 0;
	menu.frame = frame;
	frame.line = Box(0, 0, 100, 1, 0xff46dacb);
	if (!caption) frame.header = Label(5, 2, 76, 9, "<c 60ebdf>M I S S I O N   C O N T R O L     /     SPACE EXPLORERS</c>");
	return menu;
}

private func Display()
{
	var menu = NewPanel(), frame = menu.frame;
	if (draft) DisplayConfiguration(frame);
	else DisplayBriefing(frame);
	if (panel) GuiClose(panel);
	panel = GuiOpen(menu);
}

public func Customize()
{
	if (countdown || draft || (mission && mission.fixed)) return;
	EndBriefing();
	// Copy the rows too. Editing a quantity must not change the confirmed cargo.
	Sound("UI::Open", {global = true, volume = 55});
	draft = {craft = selection, cargo = []};
	for (var entry in supplies) PushBack(draft.cargo, entry[:]);
	Display();
}

public func Cancel()
{
	if (!draft) return;
	Sound("UI::Close", {global = true, volume = 55});
	draft = nil;
	Display();
}

public func Confirm()
{
	if (!draft) return;
	if (Mass(draft.cargo) > capacities[draft.craft]) return Sound("UI::Error", {global = true, volume = 50});
	Sound("UI::Confirmed", {global = true, volume = 60});
	selection = draft.craft;
	supplies = draft.cargo;
	draft = nil;
	Display();
}

public func SelectCraft(int index)
{
	if (!draft || index < 0 || index >= GetLength(capacities)) return;
	Sound("UI::Select", {global = true, volume = 55});
	draft.craft = index;
	Display();
}

public func Change(int delta)
{
	if (!draft || !delta || Abs(delta) > GetLength(draft.cargo)) return;
	var entry = draft.cargo[Abs(delta) - 1];
	if (delta > 0)
	{
		if (Mass(draft.cargo) + entry[1] * entry[0]->GetDefMass() > capacities[draft.craft]) return Sound("UI::Error", {global = true, volume = 50});
		entry[2] += entry[1];
	}
	else entry[2] = Max(0, entry[2] - entry[1]);
	Sound("UI::Click2", {global = true, volume = 55, pitch = Sign(delta) * 16});
	Display();
}

public func Launch()
{
	if (caption || countdown || draft || Mass(supplies) > capacities[selection]) return;
	if (intro)
	{
		EndBriefing();
		Display();
		return;
	}
	Sound("UI::Close", {global = true, volume = 50});
	countdown = 1;
	craft = GameCall("LaunchMission", selection);
	for (var entry in supplies)
		if (entry[2]) craft->CreateContents(entry[0], entry[2]);
	SetPosition(craft->GetX(), craft->GetY());
	MissionCamera->Orbit(craft, 72, 72);
	AddTimer(this.Tick, 1);
}

// Large segmented lettering in font-relative units stays centered in each viewport.
private func Count(int number)
{
	if (number) Sound("UI::Tick", {global = true, volume = 78, pitch = (3 - number) * 18});
	else Sound("UI::Ding", {global = true, volume = 76});
	if (counter) GuiClose(counter);
	var display = Box(0, 0, 100, 100, 0);
	display.Style = GUI_Multiple | GUI_IgnoreMouse;
	display.Priority = 1001;
	var bars = [[0,0,50,9], [41,0,50,39], [41,35,50,74], [0,65,50,74],
	            [0,35,9,74], [0,0,9,39], [0,33,50,42], [23,33,50,42]];
	if (number == 3) Glyph(display, bars, [0,1,2,3,6], -25, 0xffffffff);
	if (number == 2) Glyph(display, bars, [0,1,3,4,6], -25, 0xffffffff);
	if (number == 1) Glyph(display, [[6,0,25,9], [16,0,25,74], [0,65,41,74]], [0,1,2], -20, 0xffffffff);
	if (!number)
	{
		Glyph(display, bars, [0,2,3,4,5,7], -56, 0xff54ffdd);
		Glyph(display, bars, [0,1,2,3,4,5], 6, 0xff54ffdd);
	}
	counter = GuiOpen(display);
}

private func Glyph(proplist display, array bars, array segments, int x, int color)
{
	for (var pad in [2, 0])
		for (var i in segments)
		{
			var bar = bars[i], ink = color;
			if (pad) ink = 0xff092037;
			display[Format("bar%d_%d_%d", x + 60, i, pad)] = {
				Left = Format("50%%%s", ToEmString(x + bar[0] - pad)),
				Right = Format("50%%%s", ToEmString(x + bar[2] + pad)),
				Top = Format("50%%%s", ToEmString(bar[1] - 37 - pad)),
				Bottom = Format("50%%%s", ToEmString(bar[3] - 37 + pad)),
				BackgroundColor = ink, Priority = 3 - pad, Style = GUI_IgnoreMouse
			};
		}
}

private func Tick()
{
	var t = countdown++ - 8;
	// Gravity runs even before the flight controller starts.
	if (t <= 108 && selection != 3)
	{
		craft->SetSpeed(0, 0);
		craft->SetPosition(GetX(), GetY());
	}
	if (t < 0)
	{
		var shift = (8 + t) * 100 / 8;
		GuiUpdate({Top = Format("-%d%%", shift), Bottom = Format("%d%%", 100 - shift)}, panel);
		return;
	}
	if (!t)
	{
		GuiClose(panel);
		RemoveTimer(this.RotatePreview);
	}
	if (t <= 108 && !(t % 36)) Count(3 - t / 36);
	if (t >= 36 && t <= 108) MissionCamera->Orbit(craft, 108 - t, 72);
	if (t == 108)
	{
		for (var i = 0; i < GetPlayerCount(); ++i)
		{
			var crew = GetPlayer(GetPlayerByIndex(i))->GetCrew(0);
			if (!crew || crew->Contained() != this) continue;
			crew->Exit();
			craft->Board(crew);
		}
		GameCall("StartMission", selection);
	}
	if (t >= 128)
	{
		GuiClose(counter);
		RemoveObject();
	}
}
