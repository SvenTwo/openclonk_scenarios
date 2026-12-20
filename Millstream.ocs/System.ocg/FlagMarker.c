#appendto Library_Flag_Marker

protected func Initialize()
{
	_inherited(...);
	if (GetOwner() == NO_OWNER)
		this.Visibility = VIS_Editor;
}
