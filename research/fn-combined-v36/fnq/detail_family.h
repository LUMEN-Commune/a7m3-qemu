#ifndef DETAIL_FAMILY_H
#define DETAIL_FAMILY_H

enum detail_family { BELT_UNKNOWN, BELT_SETTING, BELT_DATA };

/* Exact 4.04 page resources with an instance factory and a native typed belt
 * check. Layout presence is always checked again on the actual live view. */
static const struct family_entry { const char *rtti; enum detail_family family; unsigned up,down,confirm; } detail_families[] = {
    {"15ViewAutoDualRec", BELT_SETTING, 1, 2, 5},
    {"29ViewCommonDedicatedScreenFunc", BELT_SETTING, 2, 3, 1},
    {"25ViewCommonShootingSetting", BELT_SETTING, 4, 5, 3},
    {"15ViewCustomZebra", BELT_SETTING, 4, 5, 1},
    {"19ViewFinderFrameRate", BELT_SETTING, 2, 3, 1},
    {"13ViewFocusArea", BELT_SETTING, 1, 2, 3},
    {"15ViewFocusArea_C", BELT_SETTING, 1, 2, 3},
    {"16ViewIsoAutoMinSS", BELT_SETTING, 2, 3, 1},
    {"18ViewIsoSensitivity", BELT_SETTING, 5, 6, 2},
    {"17ViewLcdBrightness", BELT_SETTING, 0, 0, 0},
    {"16ViewMovieExpMode", BELT_SETTING, 3, 4, 2},
    {"22ViewSelfTimerOnBracket", BELT_SETTING, 1, 2, 5},
    {"18ViewSLogDispAssist", BELT_SETTING, 1, 2, 3},
    {"17ViewAutoSelection", BELT_DATA, 4, 5, 3},
    {"23ViewContPriorityExpMode", BELT_DATA, 1, 2, 4},
    {"17ViewCreativeStyle", BELT_DATA, 3, 4, 2},
    {"13ViewFocusMode", BELT_DATA, 1, 2, 3},
    {"16ViewRecDriveMode", BELT_DATA, 4, 5, 3},
    {"16ViewScnSelection", BELT_DATA, 1, 2, 4},
    {"16ViewSmileShutter", BELT_DATA, 4, 5, 3},
    {"16ViewWhiteBalance", BELT_DATA, 1, 2, 3},
};

static const struct family_entry *family_entry_for(void *view) {
    for (size_t i=0;i<sizeof(detail_families)/sizeof(detail_families[0]);++i)
        if (named(view,detail_families[i].rtti)) return &detail_families[i];
    return NULL;
}

static inline enum detail_family family_of(void *view) {
    const struct family_entry *entry=family_entry_for(view);
    return entry?entry->family:BELT_UNKNOWN;
}
#endif
