// tonky.cc still runs the pre-player-proplist engine (75af1dc5c).
// Only packaged with Space Explorers for that client.
global func GetPlayer(int number)
{
	return {
		number = number,
		GetCrew = Global.SpaceCrew,
		GetColor = Global.SpacePlayerColor,
		GetControlAssignment = Global.SpaceControl,
		SetViewTarget = Global.SpaceView,
		GetViewTarget = Global.SpaceViewTarget,
		ResetCursorView = Global.SpaceResetView
	};
}

global func SpaceCrew(int index) { return GetCrew(this.number, index); }
global func SpacePlayerColor() { return GetPlayerColor(this.number); }
global func SpaceControl(int ctrl, bool readable, bool short_name)
{
	return GetPlayerControlAssignment(this.number, ctrl, readable, short_name);
}
global func SpaceView(object target, bool immediate) { SetPlrView(this.number, target, immediate); }
global func SpaceViewTarget() { return GetPlrView(this.number); }
global func SpaceResetView(bool immediate) { ResetCursorView(this.number, immediate); }
