#pragma once

/* What lowers the city sentiment most. The mood warning names the cause with
   the WarningId lines 117 to 121 in the same order. */
typedef enum LowMoodCause {
    LowMoodCauseNone = 0,
    LowMoodCauseFood = 1,
    LowMoodCauseJobs = 2,
    LowMoodCauseTaxes = 3,
    LowMoodCauseWages = 4,
    LowMoodCauseSlums = 5
} LowMoodCause;
