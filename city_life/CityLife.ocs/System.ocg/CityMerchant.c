#appendto Dialogue
func Dlg_CityMerchant_1(object clonk)
{
    MessageBox("I buy ruby 10, amethyst 10, iron ore 3, gold nuggets 5, and coal 2 gold each. Payment drops here for you to collect.", clonk);
    return true;
}
func Dlg_CityMerchant_2(object clonk)
{
    MessageBox("Sell the resources you are carrying?",clonk,clonk,false,nil,[["Sell carried resources", "Dlg_CityMerchant_Sell"],["Not now", "StopDialogue()"]]);
    SetDialogueProgress(1);
    return true;
}
func Dlg_CityMerchant_Sell(object clonk)
{
    var amount=GameCall("CitySell",clonk);
    MessageBox(Format("Sold for %d gold. Pick up the gold dropped beside me.",amount),clonk);
    SetDialogueProgress(1);
    return true;
}
