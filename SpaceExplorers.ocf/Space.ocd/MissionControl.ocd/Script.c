// One shared manifest and countdown for the whole crew.
// Each supply specifies an item, the size of one shipment and the initial quantity.
local supplies, ocean, selection, panel, countdown;
local draft;
local capacities = [1200, 650, 900, 1200];
local Name = "Mission Control";

public func Prepare(bool water, array cargo)
{
	this.Visibility = VIS_None;
	ocean = water;
	if (ocean) SetGraphics("Pelagos");
	AddTimer(this.RotatePreview, 1);
	supplies = cargo;
	selection = 0;
	if (ocean) selection = 2;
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
	if (!panel) Display();
}

public func ContainedDown() { return true; }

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
			if (!entry[2] && GetIndexOf([Hammer, Wood, Metal, Pipe, WallKit], entry[0]) >= 0)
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

private func DisplayBriefing(proplist frame)
{
	var title = "07    /    Asteroid mining";
	var report = "A survey probe caught a flash of red on a small asteroid orbiting Jupiter. The rock looks barren from here, but the scanner picked up more glints deep below the surface.";
	var objective = "Find the ruby deposits. Watch your footing out there. One good jump could take you a long way.";
	if (ocean)
	{
		title = "08    /    Pelagios V";
		report = "Our probe picked up signs of life beneath the ice of Pelagios V. We still do not know what lives there. The last transmission ended with a series of small explosions.";
		objective = "Bring home one living specimen. Approach with care.";
	}
	frame.globe = Box(55, 11, 97, 76, 0);
	frame.globe.Symbol = this;
	frame.title = Label(5, 19, 55, 27, Format("<c 60ebdf>%s</c>", title));
	frame.report = Label(5, 26, 53, 54, report);
	frame.objective = Label(5, 53, 53, 68, Format("<c fdc384>%s</c>", objective));
	frame.launch = Box(5, 78, 62, 94, 0xff087765);
	var caption = "L A U N C H";
	if (countdown)
	{
		caption = Format("T  -  %d", countdown);
		frame.launch.BackgroundColor = 0xff996120;
	}
	else
	{
		Button(frame.launch, "Launch", 0, 0xff10977a);
		frame.customize = Button(Box(65, 80, 95, 92, 0xff203c56), "Customize", 0, 0xff306079);
		frame.customize.text = Label(0, 0, 100, 100, "Customize Lander", true);
	}
	frame.launch.text = Label(0, 0, 100, 100, caption, true);
}

private func Display()
{
	var menu = Box(0, 0, 100, 100, 0xa0000810);
	menu.Style = GUI_Multiple;
	menu.Priority = 1000;
	var frame = Box(5, 4, 95, 96, 0xff0b192a);
	frame.Style = 0;
	menu.frame = frame;
	frame.line = Box(0, 0, 100, 1, 0xff46dacb);
	frame.header = Label(5, 2, 76, 9, "<c 60ebdf>M I S S I O N   C O N T R O L     /     SPACE EXPLORERS</c>");
	if (draft) DisplayConfiguration(frame);
	else DisplayBriefing(frame);
	if (panel) GuiClose(panel);
	panel = GuiOpen(menu);
}

public func Customize()
{
	if (countdown || draft) return;
	// Copy the rows too. Editing a quantity must not change the confirmed cargo.
	draft = {craft = selection, cargo = []};
	for (var entry in supplies) PushBack(draft.cargo, entry[:]);
	Display();
}

public func Cancel()
{
	if (!draft) return;
	draft = nil;
	Display();
}

public func Confirm()
{
	if (!draft || Mass(draft.cargo) > capacities[draft.craft]) return;
	selection = draft.craft;
	supplies = draft.cargo;
	draft = nil;
	Display();
}

public func SelectCraft(int index)
{
	if (!draft || index < 0 || index >= GetLength(capacities)) return;
	draft.craft = index;
	Display();
}

public func Change(int delta)
{
	if (!draft || !delta || Abs(delta) > GetLength(draft.cargo)) return;
	var entry = draft.cargo[Abs(delta) - 1];
	if (delta > 0)
	{
		if (Mass(draft.cargo) + entry[1] * entry[0]->GetDefMass() > capacities[draft.craft]) return;
		entry[2] += entry[1];
	}
	else entry[2] = Max(0, entry[2] - entry[1]);
	Display();
}

public func Launch()
{
	if (countdown || draft || Mass(supplies) > capacities[selection]) return;
	countdown = 3;
	Display();
	ScheduleCall(this, "Tick", 36, 3);
}

private func Tick()
{
	if (--countdown) return Display();
	GuiClose(panel);
	var craft = GameCall("LaunchMission", selection);
	for (var entry in supplies)
		if (entry[2]) craft->CreateContents(entry[0], entry[2]);
	for (var i = 0; i < GetPlayerCount(); ++i)
	{
		var crew = GetPlayer(GetPlayerByIndex(i))->GetCrew(0);
		if (!crew || crew->Contained() != this) continue;
		crew->Exit();
		craft->Board(crew);
	}
	if (!ocean && !selection && craft->GetPilot()) craft->Launch(craft->GetPilot(), true);
	RemoveObject();
}
