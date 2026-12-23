public func Equip(object crew)
{
	crew->SetSkin(2); // The alchemist's coat forms the pressure suit.
	crew->SetColor(0xffffff);
	crew->AttachMesh(SpaceHelmet, "skeleton_head", "main",
	                 Trans_Mul(Trans_Translate(900, 0, 0), Trans_Rotate(90, 1, 0, 0), Trans_Rotate(90, 0, 1, 0), Trans_Scale(800)));
}
