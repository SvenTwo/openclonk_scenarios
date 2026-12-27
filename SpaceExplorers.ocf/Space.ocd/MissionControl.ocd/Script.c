// One shared manifest and countdown for the whole crew.
// Each supply specifies an item, the size of one shipment and the initial quantity.
local supplies, ocean, selection, panel, countdown;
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
}

// Rotate the picture only. The GUI keeps the same object through cargo edits.
private func RotatePreview()
{
	var spin = Trans_Rotate(FrameCounter() % 360, 0, 1, 0);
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

private func Mass()
{
	var mass = 0;
	for (var entry in supplies) mass += entry[0]->GetDefMass() * entry[2];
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
	if (i == selection) color = 0xff15525c;
	var card = Button(Box(x, 32, x + 22, 51, color), "SelectCraft", i, 0xff25445b);
	card.preview = Box(2, 6, 44, 94, 0);
	card.preview.Symbol = LunarLander;
	if (!i) card.preview.Symbol = ShuttleIcon;
	if (i == 3) card.preview.Symbol = SpaceBase;
	if (i == 1) card.preview.GraphicsName = "V1";
	card.title = Label(46, 10, 99, 42, ["Shuttle", "Lander V1", "Lander V2", "Base"][i]);
	card.mode = Label(46, 38, 99, 64, Format("<c 9addec>%s</c>", ["Assisted", "Manual", "Manual", "On site"][i]));
	card.limit = Label(46, 64, 99, 90, Format("%d kg", capacities[i]));
	if (i == selection) card.edge = Box(0, 96, 100, 100, 0xff4affe2);
	return card;
}

private func Slot(int i, int pos, bool packed)
{
	var entry = supplies[i], item = entry[0];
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
	if (!packed && Mass() + entry[1] * item->GetDefMass() > capacities[selection])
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
		for (var entry in supplies)
			if (!entry[2] && GetIndexOf([Hammer, Wood, Metal, Pipe, WallKit], entry[0]) >= 0)
				return Format("<c ffaa75>Recommended for capture: %s</c>", entry[0]->GetName());
	return "<c 9ab7cd>Click a stack to load or unload one batch.</c>";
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
	frame.header = Label(3, 2, 70, 9, "<c 60ebdf>M I S S I O N   C O N T R O L     /     SPACE EXPLORERS</c>");
	var title = "07    /    Asteroid mining", goal = "Reach the ruby deposits beneath the rocky crust.";
	var danger = "Blast a path through granite. Watch your footing in low gravity.";
	frame.globe = Box(77, 2, 98, 30, 0);
	frame.globe.Symbol = this;
	if (ocean)
	{
		title = "08    /    Pelagios V";
		goal = "Land on a polar ice cap and bring home a live Mysterious Fish.";
		danger = "Avoid electric shocks. Seal a pit and pump it dry to catch the fish.";
	}
	if (ocean && selection == 3) goal = "Start on the ice and return a live Mysterious Fish to the parked shuttle.";
	frame.title = Label(3, 9, 76, 15, title);
	frame.goal = Label(3, 15, 77, 20, goal);
	frame.risk = Label(3, 20, 77, 26, Format("<c fdc384>%s</c>", danger));
	frame.choose = Label(3, 26, 70, 32, "<c 60ebdf>01    SELECT START</c>");
	for (var i = 0; i < GetLength(capacities); ++i) frame[Format("craft%d", i)] = Craft(i);
	frame.stock = Label(3, 52, 47, 59, "<c 60ebdf>02    SUPPLIES</c>     + Load");
	frame.hold = Label(50, 52, 95, 59, "<c 60ebdf>03    CARGO</c>     - Unload");
	frame.store = Box(3, 59, 47, 84, 0);
	frame.loaded = Box(50, 59, 92, 84, 0xff102439);
	frame.store.Style = frame.loaded.Style = 0;
	var pos = 0;
	for (var i = 0; i < GetLength(supplies); ++i)
	{
		var key = Format("slot%d", i);
		frame.store[key] = Slot(i, i, false);
		if (supplies[i][2]) frame.loaded[key] = Slot(i, pos++, true);
	}

	var mass = Mass(), limit = capacities[selection];
	frame.gauge = Box(94, 59, 97, 84, 0xff20354b);
	for (var i = 0; i < 10 && i * limit < mass * 10; ++i)
	{
		var color = RGB(54 + Min(201, i * 32), 223 - Max(0, i - 4) * 33, 136 - i * 7);
		frame.gauge[Format("step%d", i)] = Box(0, 91 - i * 10, 100, 100 - i * 10, color);
	}
	frame.weight = Label(50, 86, 71, 98, Format("%d / %d kg", mass, limit));
	var caption = "L A U N C H", bg = 0xff087765;
	if (selection == 3) caption = "D E P L O Y";
	if (mass > limit) { caption = "OVER LIMIT"; bg = 0xff923c39; }
	if (countdown) { caption = Format("T  -  %d", countdown); bg = 0xff996120; }
	frame.launch = Box(71, 87, 97, 97, bg);
	if (!countdown && mass <= limit) Button(frame.launch, "Launch", 0, 0xff10977a);
	frame.launch.text = Label(0, 0, 100, 100, caption, true);
	var note = SupplyHint();
	if (mass > limit) note = Format("<c ffaa75>Unload %d kg or select more capacity.</c>", mass - limit);
	if (countdown) note = "<c 60ebdf>Cargo locked. Stand by.</c>";
	frame.note = Label(3, 86, 48, 98, note);
	if (panel) GuiClose(panel);
	panel = GuiOpen(menu);
}

public func SelectCraft(int index)
{
	if (countdown || index < 0 || index >= GetLength(capacities)) return;
	selection = index;
	Display();
}

public func Change(int delta)
{
	var entry = supplies[Abs(delta) - 1];
	if (countdown || !entry) return;
	if (delta > 0)
	{
		if (Mass() + entry[1] * entry[0]->GetDefMass() > capacities[selection]) return;
		entry[2] += entry[1];
	}
	else entry[2] = Max(0, entry[2] - entry[1]);
	Display();
}

public func Launch()
{
	if (countdown || Mass() > capacities[selection]) return;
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
