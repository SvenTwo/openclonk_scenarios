#include Library_Plant
#include Library_Tree

local Name = "Ember willow";
local Touchable = 0;

// The dead wood neither grows nor spreads. Library_Tree randomizes yaw.
public func IsBurnedTree() { return true; }

local leaves, sprays, phase, flutter, amplitude;

// Bind after choosing the mesh variant. Three waves meet at the wrap seam.
public func StartWind()
{
	phase = 1080 * GetX() / LandscapeWidth() + RandomX(-28, 28);
	flutter = Random(360);
	amplitude = RandomX(1350, 2000);
	leaves = TransformBone("Leaves", Trans_Rotate(1, 0, 1, 0), 1, Anim_Const(1000));
	sprays = TransformBone("Sprays", Trans_Rotate(1, 0, 1, 0), 2, Anim_Const(1000));
	AddTimer(this.Sway, 2);
}

private func Sway()
{
	var frame = FrameCounter() % 360;
	var gust = Sin(2 * frame - phase, amplitude);
	// Inverse yaw maps landscape X into each tree's local bone coordinates.
	var yaw = this.MeshTransformation;
	var dx = gust + Sin(5 * frame + flutter, 360);
	SetAnimationBoneTransform(leaves, WindPose(yaw, dx));
	dx = gust + Sin(6 * frame - flutter, 440);
	SetAnimationBoneTransform(sprays, WindPose(yaw, dx));
}

private func WindPose(array yaw, int dx)
{
	// A slight twist keeps the rotation axis defined during bone decomposition.
	return Trans_Mul(Trans_Translate(dx * yaw[0] / 1000, 0, dx * yaw[2] / 1000), Trans_Rotate(1, 0, 1, 0));
}

public func ChopDown()
{
	Sound("Environment::Tree::Crack");
	for (var i = 0; i < 4; ++i)
	{
		var log = CreateObject(Wood, 0, 10 - i * 5);
		log->SetClrModulation(RGB(145, 100, 83));
		log->SetXDir(RandomX(-12, 12));
		log->SetRDir(RandomX(-8, 8));
	}
	RemoveObject();
}
