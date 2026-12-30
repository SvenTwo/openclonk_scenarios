#appendto AshWillow

public func StartWind()
{
	// Shear around the root, independent of the yaw of the 3D model.
	var lean = RandomX(320, 540);
	SetObjDrawTransform(1000, -lean, 27 * lean, 0, 1000, 0);
	return _inherited(...);
}

private func WindPose(array yaw, int dx)
{
	var wind = DustWind(GetX() + 14, GetY() - 18);
	if (!wind) return _inherited(yaw, dx, ...);
	// The willow weights hold the attachment points still. Lift and stream
	// the hanging tips downwind, transforming world X back into local X/Z.
	var reach = 11500 + 6 * wind + dx / 2;
	return Trans_Mul(Trans_Translate(reach * yaw[0] / 1000, -10500 + dx, reach * yaw[2] / 1000), Trans_Rotate(1, 0, 1, 0));
}
