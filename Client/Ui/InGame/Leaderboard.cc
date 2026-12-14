#include <Client/Ui/InGame/GameInfo.hh>

#include <Client/Ui/Container.hh>

#include <Client/Game.hh>

#include <format>
#include <string>

using namespace Ui;

static constexpr float LEADERBOARD_WIDTH = 180;

LeaderboardSlot::LeaderboardSlot(uint8_t p)
    : Element(LEADERBOARD_WIDTH, 18), pos(p) {
  ratio.set(1);
  style.animate = [this](Element&, Renderer&) {
    if (pos >= Game::simulation.arena_info.get_player_count())
      return;
    float r = 1;
    if (((float)Game::simulation.arena_info.get_scores({0})) != 0)
      r = (float)Game::simulation.arena_info.get_scores({pos}) /
          (float)Game::simulation.arena_info.get_scores({0});
    ratio.set(r);
    ratio.step(Ui::lerp_amount);
  };
}

void LeaderboardSlot::on_render(Renderer& ctx) {
  // we do not hide it though
  if (pos >= Game::simulation.arena_info.get_player_count())
    return;
  ctx.set_stroke(0xff222222);
  ctx.set_line_width(height);
  ctx.round_line_cap();
  ctx.begin_path();
  ctx.move_to(-(width - height) / 2, 0);
  ctx.line_to((width - height) / 2, 0);
  ctx.stroke();
  ctx.set_stroke(FLOWER_COLORS[Game::simulation.arena_info.get_colors({pos})]);
  ctx.set_line_width(height * 0.8);
  ctx.begin_path();
  ctx.move_to(-(width - height) / 2, 0);
  ctx.line_to(-(width - height) / 2 + (width - height) * (std::max((float)ratio, 0.0001f)), 0);
  ctx.stroke();
  std::string format_string =
      std::format("{} - {}",
                  Game::simulation.arena_info.get_names({pos}).size() == 0
                      ? "Unnamed"
                      : Game::simulation.arena_info.get_names({pos}),
                  format_score((float)Game::simulation.arena_info.get_scores({pos})));
  ctx.set_fill(0xffffffff);
  ctx.set_stroke(0xff222222);
  ctx.center_text_align();
  ctx.center_text_baseline();
  ctx.set_text_size(height * 0.75);
  ctx.set_line_width(height * 0.75 * 0.12);
  ctx.stroke_text(format_string.c_str());
  ctx.fill_text(format_string.c_str());
}

std::unique_ptr<Element> Ui::make_leaderboard() {
  auto leaderboard = el<VContainer>(
      make_children(
          el<Container>(
              make_children(el<DynamicText>(
                  18,
                  []() {
                    std::string format_string{"1 Flower"};
                    if (Game::simulation.arena_info.get_player_count() != 1)
                      format_string =
                          std::format("{} Flowers",
                                      Game::simulation.arena_info.get_player_count());
                    return format_string;
                  })),
              LEADERBOARD_WIDTH + 20, 48,
              Style{.fill = 0xff55bb55, .line_width = 6, .round_radius = 7}),
          el<VContainer>(
              Ui::make_range(0, LEADERBOARD_SIZE,
                             [](uint32_t i) {
                               return static_cast<std::unique_ptr<Element>>(
                                   el<LeaderboardSlot>(i));
                             }),
              10, 4)),
      0, 0,
      Style{.fill = 0xff555555,
            .line_width = 6,
            .round_radius = 7,
            .should_render = []() { return Game::should_render_game_ui(); },
            .no_polling = 1});
  leaderboard->style.h_justify = Style::Right;
  leaderboard->style.v_justify = Style::Top;
  leaderboard->x = -20;
  leaderboard->y = 20;
  return leaderboard;
}