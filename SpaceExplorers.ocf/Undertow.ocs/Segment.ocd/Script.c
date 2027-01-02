// A two-pixel square transformed into a strip between world positions.
public func Stretch(int ax, int ay, int bx, int by, int width)
{
	var dx = bx-ax, dy = by-ay, length = Max(1, Distance(ax,ay,bx,by));
	SetPosition((ax+bx)/2, (ay+by)/2);
	SetObjDrawTransform(dx*500, -dy*width/length, ((ax+bx)%2)*500,
	                    dy*500,  dx*width/length, ((ay+by)%2)*500);
}
