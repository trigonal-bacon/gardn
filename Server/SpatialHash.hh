#pragma once

#include <Shared/Entity.hh>
#include <Shared/StaticData.hh>

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

class Simulation;
class Entity;

inline constexpr uint32_t GRID_SIZE = 100 * 2;
inline constexpr uint32_t MAX_GRID_X = div_round_up(ARENA_WIDTH, GRID_SIZE);
inline constexpr uint32_t MAX_GRID_Y = div_round_up(ARENA_HEIGHT, GRID_SIZE);

class SpatialHash {
  Simulation& simulation;
  std::array<std::array<std::vector<EntityID>, MAX_GRID_Y>, MAX_GRID_X> cells;
  uint32_t width;
  uint32_t height;

public:
  SpatialHash(Simulation&);
  void refresh(uint32_t, uint32_t);
  void insert(const Entity&);
  void collide(std::function<void(Simulation&, Entity&, Entity&)>);
  void query(float, float, float, float,
             std::function<void(Simulation&, Entity&)>);
};