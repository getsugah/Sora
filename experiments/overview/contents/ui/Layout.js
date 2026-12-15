// The same normalized zones drive the preview and the final rounded edges.
function zone(count, index, mode, ratio) {
    if (count === 2 || (count === 3 && mode)) {
        if (index === 0) return [0, 0, ratio, 1]
        return [ratio, (index - 1) / (count - 1), 1, index / (count - 1)]
    }
    const cols = Math.max(1, Math.ceil(Math.sqrt(count)))
    const rows = Math.max(1, Math.ceil(count / cols))
    const row = Math.floor(index / cols)
    const start = row * cols
    const offset = (cols - Math.min(cols, count - start)) / 2
    const col = index - start + offset
    return [col / cols, row / rows, (col + 1) / cols, (row + 1) / rows]
}

function geometry(zone, width, height) {
    const x = Math.round(zone[0] * width)
    const y = Math.round(zone[1] * height)
    return {x, y, width: Math.round(zone[2] * width) - x, height: Math.round(zone[3] * height) - y}
}

function choices(count) {
    if (count === 2) return ["Flottant", "Deux colonnes", "Principale à gauche"]
    if (count === 3) return ["Flottant", "Une + deux", "Principale à gauche"]
    if (count === 4) return ["Flottant", "Quatre quadrants"]
    return ["Flottant"]
}

// The dock and client list keep their order. Only the assigned zones change.
function swap(slots, source, target) {
    if (!Number.isInteger(source) || !Number.isInteger(target) ||
        source < 0 || target < 0 || source >= slots.length || target >= slots.length ||
        source === target) return slots
    const next = slots.slice()
    next[source] = slots[target]
    next[target] = slots[source]
    return next
}

function hit(cards, x, y) {
    return cards.findIndex(c => c && x >= c.x && x < c.x + c.width &&
                                      y >= c.y && y < c.y + c.height)
}
