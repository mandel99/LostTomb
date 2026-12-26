#pragma once

/* Runtime switch for the fixes of original game bugs. The reconstruction
   follows the original executable; each fix is a deliberate deviation marked
   "Fix of an original game bug". OriginalBugFixes is 1 by default and 0 when
   the environment variable LOSTTOMB_ORIGINAL_BUGS is 1, which keeps the
   original behavior (for the lockstep comparison with the original game).
   See docs/original-bug-fixes.md. */
extern int OriginalBugFixes;

void OriginalBugFixesInitialize(void);
