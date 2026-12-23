#include "refboard_board.hh"
#include "BLI_math_vector.hh"
#include "BLI_math_vector_types.hh"
#include "BLI_rect.h"
#include "DNA_vec_types.h"

namespace blender::ed::refboard {
Item &add_item(Board &board, float2 position)
{
  Item item;
  item.position = position;
  item.id = board.next_id;
  board.items.append(item);
  board.next_id++;
  return board.items.last();
}

rctf item_bounds(const Item &item)
{
  const float2 half = item.size * math::abs(item.scale) * 0.5f;
  const float2 min = item.position - half;
  const float2 max = item.position + half;

  const rctf rect = {min.x, max.x, min.y, max.y};
  return rect;
}

// Make sure position is in board view
Item *find_item_at(Board &board, float2 position)
{
  for (int i = board.items.size() - 1; i >= 0; i--) {
    const Item &item_loop = board.items[i];
    const rctf bounds = item_bounds(item_loop);

    // If you clicked the item
    if (BLI_rctf_isect_pt_v(&bounds, position)) {

      return &board.items[i];
    }
  }
  return nullptr;
}

Item *find_item_by_id(Board &board, int id)
{
  for (Item &item : board.items) {
    if (item.id == id) {
      return &item;
    }
  }
  return nullptr;
}

// Exactly as it sounds..
void deselect_all(Board &board)
{
  for (Item &item : board.items) {
    item.isSelected = false;
  }
}

void remove_selected(Board &board)
{
  board.items.remove_if([](const Item &i) { return i.isSelected; });
}

bool board_uses_image(const Board &board, const Image *image)
{
  for (const Item &item : board.items) {
    if (item.image == image) {
      return true;
    }
  }
  return false;
}

// Is anything selected
bool has_selected(const Board &board)
{
  for (const Item item : board.items) {
    if (item.isSelected) {
      return true;
    }
  }
  return false;
}
}  // namespace blender::ed::refboard
