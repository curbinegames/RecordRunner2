
#include <selectBase.h>

rec_select_sorttype_ec &operator++(rec_select_sorttype_ec &val) {
    switch (val) {
    case rec_select_sorttype_ec::LEVEL: /* è„å¿ÉãÅ[Év */
        val = rec_select_sorttype_ec::DEFAULT;
        break;
    default:
        val = static_cast<rec_select_sorttype_ec>(static_cast<int>(val) + 1);
    }
    return val;
}
