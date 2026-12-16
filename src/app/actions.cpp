#include "app/actions.hpp"

#include <algorithm>
#include <cstdlib>
#include <iterator>

namespace ley {

static bool stepAlongCol(int doneCol, int doneRow, int spanCol, int spanRow) {
    if (doneRow == spanRow) {
        return true;
    }
    return doneCol < spanCol && (1 + 2 * doneCol) * spanRow < (1 + 2 * doneRow) * spanCol;
}

std::vector<Tile> tileLine(Tile from, Tile to) {
    const int spanCol = std::abs(to.col - from.col);
    const int spanRow = std::abs(to.row - from.row);
    const int stepCol = to.col > from.col ? 1 : -1;
    const int stepRow = to.row > from.row ? 1 : -1;
    std::vector<Tile> tiles;
    Tile current = from;
    int doneCol = 0;
    int doneRow = 0;
    while (doneCol < spanCol || doneRow < spanRow) {
        if (stepAlongCol(doneCol, doneRow, spanCol, spanRow)) {
            current.col += stepCol;
            ++doneCol;
        } else {
            current.row += stepRow;
            ++doneRow;
        }
        tiles.push_back(current);
    }
    return tiles;
}

static Dir stepDir(Tile from, Tile to) {
    const auto found =
        std::ranges::find_if(allDirs, [from, to](Dir dir) { return neighbor(from, dir) == to; });
    return *found;
}

Stroke beltStroke(Tile from, Tile to, Dir dir) {
    Stroke stroke{{}, dir};
    Tile previous = from;
    for (const Tile tile : tileLine(from, to)) {
        stroke.dir = stepDir(previous, tile);
        stroke.place.push_back({previous, Kind::Path, stroke.dir, 0});
        previous = tile;
    }
    if (previous != from) {
        stroke.place.push_back({previous, Kind::Path, stroke.dir, 0});
    }
    return stroke;
}

Stroke wallStroke(Tile from, Tile to, Dir dir) {
    Stroke stroke{{{from, Kind::Wall, dir, 0}}, dir};
    for (const Tile tile : tileLine(from, to)) {
        stroke.place.push_back({tile, Kind::Wall, dir, 0});
    }
    return stroke;
}

Stroke strokeOf(Kind kind, Tile from, Tile to, Dir dir) {
    return kind == Kind::Wall ? wallStroke(from, to, dir) : beltStroke(from, to, dir);
}

template <typename Item>
static std::vector<Item> appended(std::vector<Item> base, std::vector<Item> extra) {
    base.insert(base.end(), std::make_move_iterator(extra.begin()),
                std::make_move_iterator(extra.end()));
    return base;
}

Input mergeInput(Input pending, Input next) {
    std::erase_if(pending.place, [&next](const Placement& placement) {
        return std::ranges::find(next.removals, placement.tile) != next.removals.end();
    });
    pending.move = next.move;
    pending.place = appended(std::move(pending.place), std::move(next.place));
    pending.removals = appended(std::move(pending.removals), std::move(next.removals));
    pending.edits = appended(std::move(pending.edits), std::move(next.edits));
    pending.respawn = pending.respawn || next.respawn;
    return pending;
}

Input withoutActions(Input input) {
    return Input{input.move, {}, {}, {}, false};
}

} // namespace ley
