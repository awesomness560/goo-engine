#include "refboard_board.hh"
#include "BLI_math_vector_types.hh"
namespace blender::ed::refboard {
Item &add_item(Board &board, float2 position)
{
  Item item;
  item.position = position;
  board.items.append(item);
  board.next_id++;
  return board.items[board.next_id - 1];
}

// Make sure position is in board view
Item *find_item_at(Board &board, float2 position)
{
  Item *item = nullptr;
  for (int i = board.items.size() - 1; i >= 0; i--) {
    const Item &item_loop = board.items[i];
    const float2 half = item_loop.size * 0.5f;
    const float2 min = item_loop.position - half;
    const float2 max = item_loop.position + half;

    // If you clicked on this item
    if ((position.x >= min.x && position.x <= max.x) &&
        (position.y >= min.y && position.y <= max.y))
    {
      item = &board.items[i];
      break;
    }
  }
  return item;
}

// Exactly as it sounds..
void deselect_all(Board &board)
{
  for (Item &item : board.items) {
    item.isSelected = false;
  }
}
}  // namespace blender::ed::refboard
