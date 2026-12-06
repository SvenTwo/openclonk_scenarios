#appendto Nugget
local city_currency, city_recipient;
protected func Entrance(object container)
{
    if (city_currency && container && container->GetOwner() != NO_OWNER && container->GetOCF() & OCF_CrewMember)
    {
        if (city_recipient == NO_OWNER || container->GetOwner() == city_recipient)
        {
            DoWealth(container->GetOwner(), city_currency);
            RemoveObject();
            return true;
        }
    }
    return _inherited(container, ...);
}
