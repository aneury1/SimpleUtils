#include "Table.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
struct TableModel {
  wxFont headerFont;
  wxFont bodyFont;
  wxColour outer = *wxWHITE;
  wxColour headerBackground = *wxLIGHT_GREY;
  wxColour headerText = *wxBLACK;
  wxColour bodyBackground = *wxWHITE;
  wxColour stripeBackground = *wxWHITE;
  bool hasStripe = false;
  wxColour rowText = *wxBLACK;
  wxColour border = *wxLIGHT_GREY;
  wxColour selectedBackground = *wxBLUE;
  wxColour selectedText = *wxWHITE;
  wxColour disabledText = *wxLIGHT_GREY;
  std::vector<wxString> headers;
  std::vector<std::vector<wxString>> rows;
  std::vector<int> widths;
  int headerHeight = 38;
  int rowHeight = 36;
  int selectedRow = -1;
  bool multiSelect = false;
  std::vector<int> selectedRows;
  bool enabled = true;
};

class TableHeaderControl final : public wxControl {
 public:
  TableHeaderControl(wxWindow* parent, TableModel* model)
      : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                  wxBORDER_NONE | wxWANTS_CHARS),
        model_(model) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    Bind(wxEVT_PAINT, &TableHeaderControl::OnPaint, this);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(model_->headerBackground));
      dc.Clear();
      dc.SetFont(model_->headerFont);
      dc.SetTextForeground(model_->headerText);
    } else {
      fillRect(*gc, size.x, size.y, model_->headerBackground);
      gc->SetFont(model_->headerFont, model_->headerText);
    }
    int x = 0;
    for (std::size_t col = 0; col < model_->headers.size(); ++col) {
      const int width = col < model_->widths.size() ? model_->widths[col] : 0;
      if (width <= 0)
        continue;
      const wxRect cell(x, 0, width, size.y);
      if (!gc) {
        dc.SetClippingRegion(cell);
        const wxSize extent = dc.GetTextExtent(model_->headers[col]);
        dc.DrawText(model_->headers[col], cell.x + 12,
                    cell.y + (cell.height - extent.y) / 2);
        dc.DestroyClippingRegion();
      } else {
        gc->Clip(cell.x, cell.y, cell.width, cell.height);
        double tw = 0.0;
        double th = 0.0;
        gc->GetTextExtent(model_->headers[col], &tw, &th);
        gc->DrawText(model_->headers[col], cell.x + 12.0,
                     cell.y + (cell.height - th) / 2.0);
        gc->ResetClip();
      }
      x += width;
    }
    if (!gc) {
      dc.SetPen(wxPen(model_->border, 1));
      dc.DrawLine(0, size.y - 1, size.x, size.y - 1);
    } else {
      gc->SetPen(wxPen(model_->border, 1));
      gc->StrokeLine(0.0, size.y - 0.5, static_cast<double>(size.x),
                     size.y - 0.5);
    }
  }

  TableModel* model_;
};

class TableBodyControl final : public wxVListBox {
 public:
  TableBodyControl(wxWindow* parent, TableModel* model)
      : wxVListBox(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                   wxBORDER_NONE),
        model_(model) {
    Bind(wxEVT_LISTBOX, &TableBodyControl::OnListBox, this);
    Bind(wxEVT_LISTBOX_DCLICK, &TableBodyControl::OnDClick, this);
    Bind(wxEVT_LEFT_UP, &TableBodyControl::OnLeftUp, this);
  }

  std::function<void(int)> onSelect;
  std::function<void(int)> onActivate;
  std::function<void(const std::vector<int>&)> onSelectionChanged;

 private:
  wxCoord OnMeasureItem(size_t) const override { return model_->rowHeight; }

  bool isSelected(int row) const {
    if (model_->multiSelect)
      return std::find(model_->selectedRows.begin(), model_->selectedRows.end(),
                       row) != model_->selectedRows.end();
    return row == model_->selectedRow;
  }

  void OnDrawBackground(wxDC& dc, const wxRect& rect, size_t n) const override {
    const bool selected = isSelected(static_cast<int>(n));
    dc.SetPen(*wxTRANSPARENT_PEN);
    const wxColour rowBackground = (model_->hasStripe && (n % 2) == 1)
                                       ? model_->stripeBackground
                                       : model_->bodyBackground;
    dc.SetBrush(wxBrush(selected ? model_->selectedBackground : rowBackground));
    dc.DrawRectangle(rect);
  }

  void OnDrawItem(wxDC& dc, const wxRect& rect, size_t n) const override {
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush((model_->hasStripe && (n % 2) == 1)
                            ? model_->stripeBackground
                            : model_->bodyBackground));
    if (n >= model_->rows.size())
      return;
    const auto& row = model_->rows[n];
    const bool selected = isSelected(static_cast<int>(n));
    const wxColour textColor =
        selected ? model_->selectedText
                 : (model_->enabled ? model_->rowText : model_->disabledText);
    dc.SetFont(model_->bodyFont);
    dc.SetTextForeground(textColor);
    int x = rect.x;
    for (std::size_t col = 0; col < model_->headers.size(); ++col) {
      const int width = col < model_->widths.size() ? model_->widths[col] : 0;
      if (width <= 0)
        continue;
      const wxRect cell(x, rect.y, width, rect.height);
      dc.SetClippingRegion(cell);
      const wxString text = col < row.size() ? row[col] : wxString();
      const wxSize extent = dc.GetTextExtent(text);
      dc.DrawText(text, cell.x + 12, cell.y + (cell.height - extent.y) / 2);
      dc.DestroyClippingRegion();
      x += width;
    }
    dc.SetPen(wxPen(model_->border, 1));
    dc.DrawLine(rect.x, rect.GetBottom(), rect.GetRight() + 1,
                rect.GetBottom());
  }

  void OnListBox(wxCommandEvent& event) {
    event.Skip();
    if (!model_->enabled || model_->multiSelect)
      return;
    const int selection = event.GetSelection();
    auto callback = onSelect;
    if (callback)
      callback(selection);
  }

  void OnLeftUp(wxMouseEvent& event) {
    event.Skip();
    if (!model_->enabled || !model_->multiSelect)
      return;
    const int row = VirtualHitTest(event.GetY());
    if (row < 0 || row >= static_cast<int>(model_->rows.size()))
      return;
    auto& selected = model_->selectedRows;
    auto found = std::find(selected.begin(), selected.end(), row);
    if (found == selected.end())
      selected.push_back(row);
    else
      selected.erase(found);
    Refresh();
    auto selectionChanged = onSelectionChanged;
    auto callback = onSelect;
    if (selectionChanged)
      selectionChanged(selected);
    if (callback)
      callback(row);
  }

  void OnDClick(wxCommandEvent& event) {
    event.Skip();
    if (!model_->enabled)
      return;
    const int row = event.GetSelection();
    if (row < 0 || row >= static_cast<int>(model_->rows.size()))
      return;
    auto activate = onActivate;
    if (activate)
      activate(row);
  }

  TableModel* model_;
};

class TableControl final : public wxPanel {
 public:
  explicit TableControl(wxWindow* parent)
      : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                wxBORDER_NONE | wxTAB_TRAVERSAL) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    header_ = new TableHeaderControl(this, &model_);
    body_ = new TableBodyControl(this, &model_);
    header_->SetMinSize(wxSize(-1, model_.headerHeight));
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(header_, 0, wxEXPAND);
    sizer->Add(body_, 1, wxEXPAND);
    SetSizer(sizer);
    Bind(wxEVT_PAINT, &TableControl::OnPaint, this);
    Bind(wxEVT_SIZE, &TableControl::OnSize, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    model_.enabled = enabled;
    body_->onSelect = node.onRowSelected;
    body_->onActivate = node.onRowActivated;
    body_->onSelectionChanged = node.onSelectionChanged;
    model_.multiSelect = node.multiSelect;
    model_.selectedRows = node.selectedRows;
    model_.outer = inheritedBackground;
    model_.headerBackground = parseColor(theme.surfaceAlt.hex(), *wxLIGHT_GREY);
    model_.headerText = parseColor(theme.mutedText.hex(), *wxBLACK);
    model_.bodyBackground = parseColor(theme.surface.hex(), *wxWHITE);
    model_.rowText = parseColor(theme.bodyText.hex(), *wxBLACK);
    model_.border = parseColor(theme.border.hex(), *wxLIGHT_GREY);
    const VariantColors primary = variantColors(theme, Variant::Primary);
    model_.selectedBackground =
        parseColor(theme.selectionBackground.hex(), primary.subtleBackground);
    model_.selectedText =
        parseColor(theme.selectionText.hex(),
                   theme.palette(Variant::Primary).outlineText.empty()
                       ? model_.rowText
                       : primary.subtleText);
    model_.disabledText =
        parseColor(theme.disabledText.hex(), wxColour(108, 117, 125));
    if (!node.modifier.backgroundColor.empty()) {
      model_.bodyBackground =
          parseColor(node.modifier.backgroundColor, model_.bodyBackground);
    }
    if (!node.modifier.borderColor.empty())
      model_.border = parseColor(node.modifier.borderColor, model_.border);
    if (!node.modifier.foregroundColor.empty())
      model_.rowText =
          parseColor(node.modifier.foregroundColor, model_.rowText);
    model_.hasStripe = !node.modifier.stripeColor.empty();
    model_.stripeBackground =
        model_.hasStripe
            ? parseColor(node.modifier.stripeColor, model_.bodyBackground)
            : model_.bodyBackground;
    model_.headerFont = makeFont(theme.fontSmall, true);
    model_.bodyFont = makeFont(theme.fontBody, false);
    model_.headerHeight = std::max(1, theme.tableHeaderHeight);
    model_.rowHeight = std::max(1, theme.tableRowHeight);

    std::vector<std::vector<wxString>> rows;
    rows.reserve(node.rows.size());
    std::size_t columns = node.headers.size();
    for (const auto& sourceRow : node.rows) {
      std::vector<wxString> converted;
      converted.reserve(sourceRow.size());
      for (const std::string& cell : sourceRow)
        converted.push_back(toWx(cell));
      columns = std::max(columns, converted.size());
      rows.push_back(std::move(converted));
    }
    columns = std::max<std::size_t>(1, columns);
    model_.headers.clear();
    model_.headers.reserve(columns);
    for (std::size_t col = 0; col < columns; ++col)
      model_.headers.push_back(
          col < node.headers.size() ? toWx(node.headers[col]) : wxString());
    for (auto& row : rows)
      row.resize(columns);
    model_.rows = std::move(rows);
    model_.selectedRow = node.selectedRow;
    body_->SetItemCount(model_.rows.size());
    if (!model_.multiSelect && model_.selectedRow >= 0 &&
        model_.selectedRow < static_cast<int>(model_.rows.size()))
      body_->SetSelection(model_.selectedRow);
    else
      body_->SetSelection(wxNOT_FOUND);
    body_->SetBackgroundColour(model_.bodyBackground);
    body_->Refresh();
    header_->Refresh();
    addWindowConstraint(this, node.modifier);
    recalcWidths(GetClientSize().x);
    InvalidateBestSize();
    Layout();
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    int width = 0;
    for (int columnWidth : model_.widths)
      width += columnWidth;
    const std::size_t shownRows =
        model_.rows.empty() ? 1 : std::min<std::size_t>(model_.rows.size(), 8);
    return wxSize(
        std::max(240, width),
        model_.headerHeight + static_cast<int>(shownRows) * model_.rowHeight);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    dc.SetBackground(wxBrush(model_.outer));
    dc.Clear();
    (void)size;
  }

  void OnSize(wxSizeEvent& event) {
    event.Skip();
    const int width = event.GetSize().x;
    if (width <= 0)
      return;
    recalcWidths(width);
    header_->Refresh();
    body_->Refresh();
  }

  void recalcWidths(int availableWidth) {
    const std::size_t columns = model_.headers.size();
    if (columns == 0)
      return;
    TextShaper headerShaper(model_.headerFont);
    TextShaper bodyShaper(model_.bodyFont);
    std::vector<int> weights(columns, 70);
    long long totalWeight = 0;
    for (std::size_t col = 0; col < columns; ++col) {
      int weight =
          std::max(70, headerShaper.measure(model_.headers[col]).x + 28);
      for (const auto& row : model_.rows)
        weight = std::max(weight, bodyShaper.measure(row[col]).x + 28);
      weights[col] = weight;
      totalWeight += weight;
    }
    const int target =
        availableWidth > 0 ? availableWidth : static_cast<int>(totalWeight);
    model_.widths.assign(columns, 40);
    int used = 0;
    for (std::size_t col = 0; col < columns; ++col) {
      const int width =
          std::max(40, static_cast<int>(static_cast<long long>(target) *
                                        weights[col] / totalWeight));
      model_.widths[col] = width;
      used += width;
    }
    int remainder = target - used;
    for (std::size_t col = 0; remainder != 0 && columns > 0;
         col = (col + 1) % columns) {
      if (remainder > 0) {
        ++model_.widths[col];
        --remainder;
      } else if (model_.widths[col] > 40) {
        --model_.widths[col];
        ++remainder;
      } else {
        bool canShrink = false;
        for (int width : model_.widths) {
          if (width > 40) {
            canShrink = true;
            break;
          }
        }
        if (!canShrink)
          break;
      }
    }
  }

  TableModel model_;
  TableHeaderControl* header_ = nullptr;
  TableBodyControl* body_ = nullptr;
};

}  // namespace

std::unique_ptr<Element> createTableElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<TableControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
