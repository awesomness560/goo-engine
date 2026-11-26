#pragma once
#include "BLI_math_vector_types.hh"
#include "BLI_vector.hh"
struct Image;
namespace blender::ed::refboard {
struct Item {
  int id = 0;
  bool isSelected = false;
  Image *image = nullptr;
  float2 position = {0.0f, 0.0f};
  float2 scale = {1.0f, 1.0f};
  float2 size = {100.0f, 100.0f};
  float4 color = {0.8f, 0.8f, 0.8f, 1.0f};
};

struct Board {
  Vector<Item> items;
  int next_id = 0;
};

Item &add_item(Board &board, float2 position);
}  // namespace blender::ed::refboard
