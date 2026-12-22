#appendto GUI_BuyMenu

local plates, stock;

public func Construction(...)
{
	inherited(...);
	plates = [];
	stock = [];
	// Keep the original visibility target, shop key and hover callbacks.
	container.Left = "100%-22em";
	container.Right = "100%-0.5em";
	container.Top = "3.2em";
	container.Bottom = "30em";
	container.menu = nil;
	container.Cabinet = {Bottom = "21.5em", Symbol = ElfShop};
	description_box.Top = "21.5em";
	description_box.Bottom = "23em";
	description_box.BackgroundColor = 0xee251823;
	description_box.Style = GUI_IgnoreMouse | GUI_NoCrop;
	description_box.desc_part.Left = "0.2em";
	description_box.desc_part.Bottom = "5em";
	description_box.message_part = nil;
	description_box.name_part.Text = "$ShopHint$";
}

public func Destruction(...)
{
	for (var plate in plates)
		if (plate) plate->RemoveObject();
	return inherited(...);
}

public func UpdateBuyEntry(id item, bool available, proplist entry, int index)
{
	var col = index % 3, row = index / 3;
	var plate = plates[index];
	if (!plate)
	{
		plate = CreateObject(ElfPlate);
		plates[index] = plate;
		plate.Visibility = VIS_None;
		plate->SetGraphics([nil, "Mint", "Rose"][(col+row)%3]);
	}
	stock[index] = entry;
	plate->SetGraphics(entry.graphic, item, 1, GFXOV_MODE_Picture);
	var tilt = (1-2*(index%2))*120;
	plate->SetObjDrawTransform(735, -tilt, 0, tilt, 735, 0, 1);

	var y = [18, 43, 70][row];
	var tile = {
		ID = 100+index, Target = this,
		Left = Format("%d%%", 11+27*col), Right = Format("%d%%", 35+27*col),
		Top = Format("%d%%", y), Bottom = Format("%d%%", y+24),
		BackgroundColor = {Std = 0, Hover = 0x48ffe29d},
		OnMouseIn = [GuiAction_SetTag("Hover"), GuiAction_Call(this, "HoverPlate", index)],
		OnMouseOut = [GuiAction_SetTag("Std"), GuiAction_Call(this, "LeavePlate", index)],
		OnClick = GuiAction_Call(this, "BuyPlate", index),
		Display = {Symbol = plate, Style = GUI_IgnoreMouse, Bottom = "81%"},
		TagBack = {Priority = 1, Left = "20%", Right = "80%", Top = "72%", BackgroundColor = 0xff873a1e, Style = GUI_IgnoreMouse},
		Price = {
			Left = "22%", Right = "78%", Top = "74%", Bottom = "98%",
			Priority = 2, ID = 200+index, Target = this, BackgroundColor = 0xffffffff,
			Style = GUI_IgnoreMouse | GUI_TextHCenter | GUI_TextVCenter, Text = PriceLabel(entry.cost)
		}
	};
	container.Cabinet[Format("Slot%d", index)] = tile;
	if (container_id) RefreshPrices();
	return true;
}

private func PriceLabel(int cost)
{
	if (cost > GetWealth(GetOwner())) return Format("<c c00014>%d</c>", cost);
	return Format("<c 000000>%d</c>", cost);
}

public func RefreshPrices()
{
	if (!container_id) return;
	for (var i = 0; i < GetLength(stock); ++i)
		if (!stock[i].hidden) GuiUpdateText(PriceLabel(stock[i].cost), container_id, 200+i, this);
}

public func RemoveItem(int index)
{
	LeavePlate(index, GetOwner());
	GuiClose(container_id, 100+index, this);
}

public func BuyPlate(int index, int plr)
{
	var bought = ClickBuyButton(index, index, plr);
	if (bought && !stock[index].hidden) HoverPlate(index, plr);
	return bought;
}

public func HoverPlate(int index, int plr)
{
	if (plr != GetOwner()) return;
	var entry = homebase[0]->GetEntryInformation(index);
	var title = entry.name;
	if (entry.hotkey) title = Format("%s  [%s]", title, entry.hotkey);
	GuiUpdate({Bottom = "100%"}, container_id, description_box.ID, this);
	GuiUpdateText(Format("<c ffd36b>%s</c>", title), container_id, description_name_id, this);
	GuiUpdateText(entry.desc ?? "", container_id, description_desc_id, this);
	hovered_entry_index = index;
}

public func LeavePlate(int index, int plr)
{
	if (plr == GetOwner() && hovered_entry_index == index)
	{
		GuiUpdateText("", container_id, description_desc_id, this);
		GuiUpdate({Bottom = "23em"}, container_id, description_box.ID, this);
		GuiUpdateText("$ShopHint$", container_id, description_name_id, this);
	}
}
