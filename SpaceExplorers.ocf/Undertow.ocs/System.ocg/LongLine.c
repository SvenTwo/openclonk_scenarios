#appendto GrappleRope

// This expedition carries enough line to reach the opposite shaft wall
// (400 landscape pixels across, plus clearance for the hook's arc).
public func Connect(object hook, object bow)
{
	var result = _inherited(hook, bow, ...);
	SetMaxLength(520);
	return result;
}
