#include "clocktext.h"

int main() {
    const auto winter = QDateTime::fromString("2026-01-01T23:15:12Z", Qt::ISODate);
    const auto paris = clockText(winter, "Europe/Paris", false, true);
    if (paris["time"] != "00:15:12" || paris["date"] != "vendredi 2 janvier 2026" || paris["offset"] != "UTC+01:00") return 1;
    if (clockText(winter.addMonths(6), "Europe/Paris", false, false)["offset"] != "UTC+02:00") return 2;
    if (clockText(winter, "Asia/Kathmandu", false, false)["offset"] != "UTC+05:45") return 3;
    const auto ny = clockText(winter, "America/New_York", true, false);
    if (ny["offset"] != "UTC-05:00" || ny["time"] != "6:15 PM") return 4;
    if (!clockText(winter, "Unknown/Invalid", false, true).isEmpty()) return 5;
    return 0;
}
