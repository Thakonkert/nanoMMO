#include "client/ui/person_menu.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <imgui.h>
#include "absl/strings/str_cat.h"

#include "client/i18n/translations.h"
#include "client/ui/pop_menu.h"

namespace nanommo {

namespace {

constexpr char kId[] = "##person";

struct Line {
  PersonMenu::Action action;
  std::string_view icon;
  const char* text;
};

bool Offers(PersonMenu::Action action, const PersonMenu::Standing& standing) {
  switch (action) {
    case PersonMenu::Action::kTrade:
    case PersonMenu::Action::kDuel:
    case PersonMenu::Action::kInvite:
      return !standing.away;
    case PersonMenu::Action::kGuild:
      return standing.recruits && !standing.away;
    case PersonMenu::Action::kBefriend:
      return !standing.listed;
    case PersonMenu::Action::kUnfriend:
      return standing.listed;
    case PersonMenu::Action::kWhisper:
    case PersonMenu::Action::kReport:
      break;
  }
  return true;
}

}  // namespace

bool PersonMenu::Ask(Action action, std::string_view name,
                     protocol::Input& input) {
  switch (action) {
    case Action::kTrade:
      input.mutable_trade()->set_ask(name);
      return true;
    case Action::kDuel:
      input.mutable_duel()->set_ask(name);
      return true;
    case Action::kInvite:
      input.mutable_party()->set_invite(name);
      return true;
    case Action::kGuild:
      input.mutable_guild()->set_invite(name);
      return true;
    case Action::kBefriend:
      input.mutable_friends()->set_add(name);
      return true;
    case Action::kUnfriend:
      input.mutable_friends()->set_remove(name);
      return true;
    case Action::kWhisper:
    case Action::kReport:
      break;
  }
  return false;
}

std::string PersonMenu::Begun(Action action, std::string_view name) {
  return absl::StrCat(action == Action::kReport ? "/report " : "/w ", name,
                      " ");
}

void PersonMenu::Open(std::string name, std::string under) {
  name_ = std::move(name);
  under_ = std::move(under);
  due_ = true;
}

std::optional<PersonMenu::Action> PersonMenu::Build(const Standing& standing) {
  if (std::exchange(due_, false)) {
    ImGui::OpenPopup(kId);
  }
  PopMenu menu(kId);
  if (!menu) {
    return std::nullopt;
  }
  menu.Title(name_, under_);
  constexpr std::array<Line, 8> kLines = {{
      {Action::kWhisper, "chat", N_("Whisper")},
      {Action::kTrade, "coin", N_("Trade")},
      {Action::kDuel, "sword", N_("Ask to duel")},
      {Action::kInvite, "party", N_("Invite to the party")},
      {Action::kGuild, "guild", N_("Invite to the guild")},
      {Action::kBefriend, "friends", N_("Add to friends")},
      {Action::kUnfriend, "", N_("Remove from friends")},
      {Action::kReport, "", N_("Report")},
  }};
  std::optional<Action> asked;
  for (const Line& line : kLines) {
    if (Offers(line.action, standing) && menu.Line(line.icon, Tr(line.text))) {
      asked = line.action;
    }
  }
  return asked;
}

}  // namespace nanommo
