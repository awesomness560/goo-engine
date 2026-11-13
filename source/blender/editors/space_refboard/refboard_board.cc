#include "refboard_board.hh"
#include "BLI_math_vector_types.hh"
#include "BLI_rect.h"
#include "DNA_vec_types.h"
namespace blender::ed::refboard {
Item &add_item(Board &board, float2 position)
{
  Item item;
  item.position = position;
  board.items.append(item);
  board.next_id++;
  return board.items[board.next_id - 1];
}

rctf item_bounds(const Item &item)
{
  const float2 half = item.size * 0.5f;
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

// Exactly as it sounds..
void deselect_all(Board &board)
{
  for (Item &item : board.items) {
    item.isSelected = false;
  }
}
}  // namespace blender::ed::refboard
