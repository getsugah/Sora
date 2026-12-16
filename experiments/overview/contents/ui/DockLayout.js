.pragma library

// The KWin thumbnail only exposes surface geometry. Each size has a distinct pitch.
function pitch(size) { return [53, 63, 73][size] }
function widthFor(size, count) { return [334, 400, 466][size] + pitch(size) * (count - 6) }
function countFor(width) {
    for (let size = 0; size < 3; size++) {
        const extra = (width - widthFor(size, 6)) / pitch(size)
        if (Number.isInteger(extra) && extra >= 0 && extra <= 12) return 6 + extra
    }
    return 6
}
