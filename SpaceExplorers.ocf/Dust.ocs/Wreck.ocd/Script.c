local Name = "Hull section";
local Description = "Dig it free and push it to the V1 construction site.";
local Touchable = 1;

public func Board(object crew)
{
	GameCall("AtCrash", crew);
}
