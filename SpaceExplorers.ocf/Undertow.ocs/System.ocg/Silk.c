#appendto Sword

local swing;
public func ControlUse(object crew, int x, int y)
{
	++swing;
	return _inherited(crew,x,y,...);
}

func CheckStrike(int time)
{
	var crew=Contained();
	if (crew)
	{
		crew.slash_until=FrameCounter()+5;
		for (var web in crew->FindObjects(Find_ID(WeaverWeb),Find_Distance(170)))
			web->Slash(crew,this,swing);
	}
	return _inherited(time,...);
}
