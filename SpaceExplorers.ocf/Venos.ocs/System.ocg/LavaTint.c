#appendto *

// The engine reports material transitions at the object's center. Keep any
// preexisting modulation, including alpha, and respect later color changes.
func OnMaterialChanged(int current, int previous)
{
	var result = _inherited(current, previous, ...);
	if (!this) return result;
	if (current == Material("DuroLava") || current == Material("Lava"))
	{
		if (!this.venos_heat && !Contained())
		{
			var original = GetClrModulation();
			var color = SplitRGBaValue(original);
			var hot = RGBa(color.R, color.G / 3, color.B / 4, color.Alpha);
			this.venos_heat = {original = original, hot = hot};
			SetClrModulation(hot);
		}
	}
	else if (this.venos_heat)
	{
		if (GetClrModulation() == this.venos_heat.hot)
			SetClrModulation(this.venos_heat.original);
		this.venos_heat = nil;
	}
	return result;
}
