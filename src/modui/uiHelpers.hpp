#ifndef __MODUI_UIHELPERS_HPP__
#define __MODUI_UIHELPERS_HPP__

#include <utility>
#include <imgui.h>
#include "utils/types.hpp"
#include "record/lightflow.hpp"

// ---------------------------------------------------------------------------
// [SECTION] ImGui Helper
// ---------------------------------------------------------------------------

namespace ImGui {

inline bool SimpleCombo(
  cstring label,
  i32 *currentItem,
  cstring const items[],
  i32 itemsCount,
  i32 heightInItems = -1
) {
  return Combo(label, currentItem, items, itemsCount, heightInItems);
}

#define LightFlowSettingItem(_Widget, _Label, ...) ([&]() -> bool {\
  ImGui::TableNextRow();\
  ImGui::TableNextColumn();\
  ImGui::AlignTextToFramePadding();\
  ImGui::TextUnformatted(T(_Label));\
  ImGui::TableNextColumn();\
  ImGui::SetNextItemWidth(-FLT_MIN);\
  _Widget("##" _Label, ## __VA_ARGS__);\
  /*ImGui::SetItemTooltip(T(_Tooltip)),*/\
  return ImGui::IsItemEdited();\
}())

}

namespace Ui {

template<auto ImWidgetFn>
struct LightFlowSettingItemCaller;

template<auto ImWidgetFn>
struct LightFlowSettingItem;

inline bool BeginSettingSection(
  cstring label
) {
  bool s = ImGui::BeginTable(label, 2);
  if (!s) return false;
  f32 width = std::max(ImGui::GetWindowSize().x * 0.25f, 160.0f);
  ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, width);
  ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
  return true;
}

inline void EndSettingSection() {
  ImGui::EndTable();
}

inline void NextSettingItem(
  cstring id,
  cstring tooltip = nullptr
) {
  ImGui::TableNextRow();
  ImGui::TableNextColumn();
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(T(id));
  if (tooltip) ImGui::SetItemTooltip("%s", T(tooltip));
  ImGui::TableNextColumn();
  ImGui::SetNextItemWidth(-FLT_MIN);
}

template<auto ImWidgetFn, typename ...Args>
inline bool NextSettingItem(
  cstring id,
  Args &&...args
) {
  return LightFlowSettingItem<ImWidgetFn>{}(id, nullptr, std::forward<Args>(args)...);
}

template<auto ImWidgetFn, typename ...Args>
inline bool NextSettingItemTooltip(
  cstring id,
  cstring tooltip,
  Args &&...args
) {
  return LightFlowSettingItem<ImWidgetFn>{}(id, tooltip, std::forward<Args>(args)...);
}

template<auto ImWidgetFn>
struct LightFlowSettingItem {
  template<typename ...Args>
  bool operator()(cstring id, cstring tooltip, Args &&...args) const {
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(T(id));
    if (tooltip) ImGui::SetItemTooltip("%s", T(tooltip));
    ImGui::TableNextColumn();
    ImGui::SetNextItemWidth(-FLT_MIN);
    return static_cast<const LightFlowSettingItemCaller<ImWidgetFn> *>(this)->Apply(
      (TgcString("##") + id).c_str(),
      std::forward<Args>(args)...
    );
  }
};

template<>
struct LightFlowSettingItemCaller<ImGui::SliderInt>
  : public LightFlowSettingItem<ImGui::SliderInt> {
  template<typename ...Args>
  bool Apply(cstring id, Args &&...args) const {
    return ImGui::SliderInt(id, std::forward<Args>(args)...);
  }
};

template<>
struct LightFlowSettingItemCaller<ImGui::InputInt>
  : public LightFlowSettingItem<ImGui::InputInt> {
  template<typename ...Args>
  bool Apply(cstring id, Args &&...args) const {
    return ImGui::InputInt(id, std::forward<Args>(args)...);
  }
};

template<>
struct LightFlowSettingItemCaller<ImGui::Checkbox>
  : public LightFlowSettingItem<ImGui::Checkbox> {
  template<typename ...Args>
  bool Apply(cstring id, Args &&...args) const {
    return ImGui::Checkbox(id, std::forward<Args>(args)...);
  }
};

template<>
struct LightFlowSettingItemCaller<ImGui::SimpleCombo>
  : public LightFlowSettingItem<ImGui::SimpleCombo> {
  template<typename ...Args>
  bool Apply(cstring id, Args &&...args) const {
    return ImGui::SimpleCombo(id, std::forward<Args>(args)...);
  }
};

}

#endif
