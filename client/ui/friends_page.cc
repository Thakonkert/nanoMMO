#include "client/ui/friends_page.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <imgui.h>
#include "absl/strings/substitute.h"

#include "client/i18n/names.h"
#include "client/i18n/translations.h"
#include "client/ui/control.h"
#include "client/ui/looks/dark.h"
#include "client/ui/looks/hand.h"
#include "client/ui/page_parts.h"
#include "client/ui/players_near.h"
#include "client/ui/text_box.h"
#include "client/ui/theme.h"
#include "common/content/world.h"

namespace nanommo {

std::vector<const protocol::Friend*> InOrder(const protocol::Friends& friends) {
  std::vector<const protocol::Friend*> list;
  list.reserve(friends.friends_size());
  for (const protocol::Friend& listed : friends.friends()) {
    list.push_back(&listed);
  }
  std::ranges::stable_partition(list, &protocol::Friend::online);
  return list;
}

std::string WhereIs(const protocol::Friend& listed) {
  if (!listed.online()) {
    return Tr("Offline");
  }
  return listed.has_land() && listed.land() < Lands().size()
             ? LandName(Lands()[listed.land()].name)
             : Tr("Playing");
}

FriendsPage::Choice FriendsPage::Build(const MenuPage& whole,
                                       const protocol::Friends& friends,
                                       const std::vector<PlayerNear>& near) {
  const Fonts& fonts = GetFonts();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  MenuPage page = whole;
  const float left = page.min.x;
  Choice choice;
  if (Looks()) {
    choice.action.emplace().set_look(true);
  }
  float y = page.min.y;
  y += looks::Say(draw, fonts.title, PageHead(page), {left, y}, looks::kChalk,
                  Tr("Friends"));
  if (std::optional<MenuPage> beside = SplitForPlayersNear(page)) {
    beside->min.y = y + Ui(26.0f);
    std::vector<std::string_view> known;
    known.reserve(friends.friends_size());
    for (const protocol::Friend& listed : friends.friends()) {
      known.push_back(listed.name());
    }
    if (const std::optional<std::string> name =
            near_.Build(*beside, LeaveOut(near, known), N_("Add to friends"),
                        N_("Added"))) {
      choice.action.emplace().set_add(*name);
    }
  }
  if (friends.friends().empty()) {
    y += Ui(page.small ? 10.0f : 26.0f);
    y += looks::Say(draw, fonts.text, Ui(19.0f), {left, y}, looks::kAsh,
                    Tr("Add someone by name here, or click a player in the "
                       "world. They can be offline, and they aren't told."),
                    page.wide()) +
         Ui(page.small ? 18.0f : 30.0f);
  } else {
    const auto online =
        std::ranges::count_if(friends.friends(), &protocol::Friend::online);
    y += looks::Say(draw, fonts.text, Ui(18.0f), {left, y + Ui(2.0f)},
                    looks::kAsh,
                    absl::Substitute(Tr("$0 of $1 playing now."), online,
                                     friends.friends_size())) +
         Ui(page.small ? 8.0f : 20.0f);
    MenuPage list = page;
    list.min.y = y;
    list.max.y -= TextBoxHeight() + Ui(kButtonHeight + 34.0f);
    choice.person = BuildRows(list, friends);
    y = list.max.y + Ui(12.0f);
  }
  if (AskBox("##friend", Tr("Name of a player"), name_, N_("Add to friends"),
             {left, y}, Ui(300.0f))) {
    choice.action.emplace().set_add(name_.data());
    name_.fill('\0');
  }
  return choice;
}

const protocol::Friend* FriendsPage::BuildRows(
    const MenuPage& page, const protocol::Friends& friends) {
  const Fonts& fonts = GetFonts();
  const float row = Ui(page.small ? 32.0f : 38.0f);
  const protocol::Friend* clicked = nullptr;
  ImGui::SetCursorScreenPos(page.min);
  ImGui::BeginChild("##friends", {page.wide(), std::max(page.tall(), row)},
                    ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoScrollbar);
  ImDrawList* draw = ImGui::GetWindowDrawList();
  ImVec2 at = ImGui::GetCursorScreenPos();
  const float wide = std::min(page.wide() - Ui(16.0f), Ui(760.0f));
  for (const protocol::Friend* listed : InOrder(friends)) {
    ImGui::PushID(static_cast<int>(listed->id()));
    ImGui::SetCursorScreenPos(at);
    if (Control("##row", {wide, row}) ||
        ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
      clicked = listed;
    }
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();
    if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      draw->AddRectFilled(at, {at.x + wide, at.y + row},
                          Faded(looks::kChalk, 0.07f));
    }
    const bool online = listed->online();
    const ImU32 about = online ? looks::kAsh : looks::kDust;
    looks::Say(draw, online ? fonts.bold : fonts.text, Ui(19.0f),
               {at.x + Ui(6.0f), at.y + Ui(6.0f)},
               online ? looks::kChalk : looks::kDust, listed->name());
    looks::Say(draw, fonts.text, Ui(17.0f),
               {at.x + wide * 0.42f, at.y + Ui(7.0f)}, about,
               absl::Substitute(Tr("Level $0"), listed->level()));
    looks::SayRight(draw, fonts.text, Ui(17.0f),
                    {at.x + wide - Ui(6.0f), at.y + Ui(7.0f)}, about,
                    WhereIs(*listed));
    at.y += row;
    looks::Hairline(draw, {at.x, at.y - Ui(1.0f)},
                    {at.x + wide, at.y - Ui(1.0f)},
                    Faded(looks::kChalk, 0.14f));
  }
  ImGui::SetCursorScreenPos(at);
  ImGui::Dummy({1.0f, 1.0f});
  looks::ShowMore();
  ImGui::EndChild();
  return clicked;
}

bool FriendsPage::Looks() {
  const int frame = ImGui::GetFrameCount();
  const bool opens = std::exchange(frame_, frame) != frame - 1;
  if (!opens && ImGui::GetTime() - looked_ < kLooks) {
    return false;
  }
  looked_ = ImGui::GetTime();
  return true;
}

}  // namespace nanommo
