#appendto MissionControl

local specimen, recovery, turn;

public func ShowRecovery(object sample)
{
	this.Visibility = VIS_None;
	specimen = sample;
	var menu = NewPanel(), frame = menu.frame;
	frame.title = Label(5, 15, 56, 23, "<c 60ebdf>08    /    Pelagios V</c>");
	frame.result = Label(5, 24, 54, 34, "<c fdc384>MISSION ACCOMPLISHED</c>");
	frame.report = Label(5, 37, 48, 70, "");
	frame.report.Style = GUI_IgnoreMouse;
	frame.preview = Box(49, 12, 97, 62, 0);
	frame.preview.Symbol = specimen ?? Veilfin;
	frame.rule = Box(54, 62, 92, 63, 0xff245366);
	frame.sample = Label(50, 64, 96, 72, "<c 60ebdf>Specimen collected</c>", true);
	frame.fish = Label(50, 72, 96, 80, Veilfin->GetName(), true);
	frame.finish = Button(Box(5, 78, 46, 94, 0xff087765), "Finish", 0, 0xff10977a);
	frame.finish.text = Label(0, 0, 100, 100, "Finish Mission", true);
	recovery = NewLine("The specimen from Pelagios V is alive and well.||The lab has already recorded its first electric pulse. This time, everyone was wearing gloves.");
	panel = GuiOpen(menu);
	AddTimer(this.Debrief, 1);
}

private func Debrief()
{
	if (specimen)
	{
		// Rotate only the portrait, preserving the fish's skin and swimming animation.
		turn = (turn + 1) % 360;
		specimen.PictureTransformation = Trans_Mul(Trans_Scale(850), Trans_Rotate(turn, 0, 1, 0));
	}
	if (recovery.index < GetLength(recovery.text) && TypeLetter(recovery, 1))
		GuiUpdate({frame = {report = {Text = recovery.shown}}}, panel);
}

public func Finish()
{
	if (!recovery) return;
	if (specimen) specimen.PictureTransformation = nil;
	GuiClose(panel);
	GameCall("FinishRecovery");
	RemoveObject();
}
