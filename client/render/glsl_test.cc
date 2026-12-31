#include "client/render/glsl.h"

#include <cstddef>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include <raylib.h>
#include <rlgl.h>
#include "absl/strings/str_cat.h"
#include "absl/strings/str_split.h"
#include "gtest/gtest.h"

#include "client/platform/window.h"

namespace {

std::vector<std::string> ShaderNames() {
  const FilePathList files = LoadDirectoryFiles(NANOMMO_SHADERS);
  std::vector<std::string> names;
  for (unsigned int i = 0; i < files.count; ++i) {
    names.emplace_back(GetFileName(files.paths[i]));
  }
  UnloadDirectoryFiles(files);
  return names;
}

std::string WithoutComments(std::string_view glsl) {
  std::string code;
  for (const std::string_view line : absl::StrSplit(glsl, '\n')) {
    absl::StrAppend(&code, line.substr(0, line.find("//")), "\n");
  }
  return code;
}

std::set<std::string> StructsOf(std::string_view code) {
  std::set<std::string> names;
  const std::vector<std::string_view> parts = absl::StrSplit(code, "struct ");
  for (std::size_t i = 1; i < parts.size(); ++i) {
    names.emplace(parts[i].substr(0, parts[i].find_first_of(" {")));
  }
  return names;
}

// The variables declared like `Pane pane = a ? b : c;`, which WebGL refuses.
std::vector<std::string> ChosenStructs(std::string_view code,
                                       const std::set<std::string>& structs) {
  std::vector<std::string> found;
  for (const std::string_view statement :
       absl::StrSplit(code, absl::ByAnyChar(";{}"))) {
    const std::size_t is = statement.find('=');
    const std::vector<std::string> words = absl::StrSplit(
        statement.substr(0, is), absl::ByAnyChar(" \n"), absl::SkipEmpty());
    if (is == std::string_view::npos || words.size() != 2 ||
        !structs.contains(words[0])) {
      continue;
    }
    int depth = 0;
    bool chosen = false;
    for (const char c : statement.substr(is)) {
      depth += c == '(' ? 1 : c == ')' ? -1 : 0;
      chosen |= c == '?' && depth == 0;
    }
    if (chosen) {
      found.push_back(words[1]);
    }
  }
  return found;
}

TEST(Glsl, TheBuildEmbedsEachShaderFileAsItIs) {
  std::ifstream file(NANOMMO_SHADERS "/world.frag", std::ios::binary);
  std::stringstream text;
  text << file.rdbuf();
  ASSERT_NE(nanommo::EmbeddedGlsl("world.frag"), nullptr);
  EXPECT_EQ(nanommo::EmbeddedGlsl("world.frag"), text.str());
  EXPECT_EQ(nanommo::EmbeddedGlsl("nowhere.frag"), nullptr);
}

TEST(Glsl, AnIncludeLineBecomesTheFileItNames) {
  const char* wires = nanommo::EmbeddedGlsl("wires.glsl");
  ASSERT_NE(wires, nullptr);

  const std::string whole =
      nanommo::WithIncludes("before\n#include \"wires.glsl\"\nafter\n");

  EXPECT_EQ(whole, std::string("before\n") + wires + "\nafter\n");
}

TEST(Glsl, EachIncludeLineOfASourceIsFilledIn) {
  const std::string wires = nanommo::EmbeddedGlsl("wires.glsl");

  const std::string whole = nanommo::WithIncludes(
      "#include \"wires.glsl\"\nbetween\n#include \"wires.glsl\"");

  EXPECT_EQ(whole, wires + "\nbetween\n" + wires);
}

TEST(Glsl, AnIncludeOfAFileThatIsMissingLeavesItsLineEmpty) {
  EXPECT_EQ(nanommo::WithIncludes("before\n#include \"nowhere.glsl\"\nafter"),
            "before\n\nafter");
}

TEST(Glsl, ASourceWithoutIncludesStaysAsItIs) {
  EXPECT_EQ(nanommo::WithIncludes("void main() {}\n"), "void main() {}\n");
}

TEST(Glsl, HasOneVersionWhenAShaderIncludesAnother) {
  const std::string whole = nanommo::WithIncludes(
      "#version 330\n#define MASONRY\n#include \"world.frag\"\n");
  EXPECT_TRUE(whole.starts_with("#version 330\n#define MASONRY\n"));
  EXPECT_EQ(whole.find("#version", 1), std::string::npos);
  EXPECT_NE(whole.find("Stonework Lay("), std::string::npos);
  EXPECT_NE(whole.find("void main()"), std::string::npos);
}

TEST(Glsl, DiscardsInTheShaderOfWhatPartsAlone) {
  const std::string world = nanommo::EmbeddedGlsl("world.frag");
  const std::string whole =
      nanommo::WithIncludes(nanommo::EmbeddedGlsl("parting.frag"));
  EXPECT_TRUE(whole.starts_with("#version 330\n#define PARTING\n"));
  EXPECT_EQ(whole.find("#version", 1), std::string::npos);
  EXPECT_NE(whole.find("bool Parted("), std::string::npos);

  const std::size_t discards = world.find("discard;");
  ASSERT_NE(discards, std::string::npos);
  EXPECT_EQ(world.find("discard;", discards + 1), std::string::npos);
  EXPECT_EQ(world.rfind("#ifdef PARTING", discards),
            world.rfind("#if", discards));
  EXPECT_GT(world.rfind("#ifdef PARTING", discards),
            world.rfind("#endif", discards));
}

TEST(Glsl, NoStructIsChosenByATernary) {
  std::string code;
  for (const std::string& name : ShaderNames()) {
    code += WithoutComments(nanommo::EmbeddedGlsl(name));
  }
  const std::set<std::string> structs = StructsOf(code);
  ASSERT_TRUE(structs.contains("Pane"));
  EXPECT_EQ(
      ChosenStructs("Pane a = b ? c : d; Pane e = Pane(b ? 1 : 2);", structs),
      std::vector<std::string>{"a"});

  EXPECT_EQ(ChosenStructs(code, structs), std::vector<std::string>());
}

TEST(Glsl, EachShaderCompiles) {
  const auto window = nanommo::Window::Create(
      "test", 64, 64, nanommo::Window::Visibility::kHidden);
  ASSERT_TRUE(window.ok());
  int compiled = 0;
  for (const std::string& name : ShaderNames()) {
    const bool fragment = name.ends_with(".frag");
    if (!fragment && !name.ends_with(".vert")) {
      continue;
    }
    const char* source = nanommo::EmbeddedGlsl(name);
    ASSERT_NE(source, nullptr) << name;
    const unsigned int shader =
        rlLoadShader(nanommo::WithIncludes(source).c_str(),
                     fragment ? RL_FRAGMENT_SHADER : RL_VERTEX_SHADER);
    EXPECT_NE(shader, 0u) << name;
    rlUnloadShader(shader);
    ++compiled;
  }
  EXPECT_GT(compiled, 40);
}

}  // namespace
