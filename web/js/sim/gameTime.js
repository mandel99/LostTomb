/**
 * Calendar of the city: the tick counter, the day, the month and the year.
 * Original owners: game/simulation/TickPhases.c (CityTickPhase, the tick counter wraps after 50),
 * game/simulation/DayTick.c (GameDayTick: 16-day months, 12-month years).
 */

/** Tick phases per day: the tick counter runs 0 to 50 and the day step follows the last phase. */
export const TICKS_PER_DAY = 51;
/** Last valid tick phase value. */
export const LAST_TICK = TICKS_PER_DAY - 1;
/** Days per month (the day wraps when it passes 15). */
export const DAYS_PER_MONTH = 16;
/** Months per year (the month wraps when it passes 11). */
export const MONTHS_PER_YEAR = 12;
/** Last valid day index within a month. */
export const LAST_DAY_OF_MONTH = DAYS_PER_MONTH - 1;
/** Last valid month index within a year. */
export const LAST_MONTH_OF_YEAR = MONTHS_PER_YEAR - 1;

/**
 * Advances the tick counter by one phase.
 * Mirrors CityTickPhase: `++tick > 50` resets the counter to 0 and asks for the day step.
 * @param {{tick:number}} time mutable calendar (the city state)
 * @returns {boolean} true when the day step is due in this tick
 */
export function advanceTickCounter(time) {
  time.tick += 1;
  if (time.tick > LAST_TICK) {
    time.tick = 0;
    return true;
  }
  return false;
}

/**
 * Advances the day counter by one day and reports whether the month wrapped.
 * Mirrors the first part of GameDayTick: totalDays and day increment; day > 15 wraps to 0.
 * The month itself advances later through advanceMonth, after the monthly finance step, as in C.
 * @param {{totalDays:number, day:number}} time mutable calendar
 * @returns {boolean} true when the day wrapped and a month has ended
 */
export function advanceDay(time) {
  time.totalDays = (time.totalDays + 1) >>> 0;
  time.day += 1;
  if (time.day > LAST_DAY_OF_MONTH) {
    time.day = 0;
    return true;
  }
  return false;
}

/**
 * Advances the month counter after a month has ended.
 * Mirrors `++month` in GameDayTick; the new value 0 to 11 is a normal month and 12 starts a new year.
 * @param {{month:number}} time mutable calendar
 * @returns {boolean} true when the month wrapped into a new year (month is then reset to 0)
 */
export function advanceMonth(time) {
  time.month += 1;
  if (time.month > LAST_MONTH_OF_YEAR) {
    time.month = 0;
    return true;
  }
  return false;
}

/**
 * Advances the year counter after a year has ended.
 * @param {{year:number}} time mutable calendar
 */
export function advanceYear(time) {
  time.year += 1;
}

/**
 * Emits a calendar event through the optional state callback.
 * @param {{onEvent?:Function}} state city state
 * @param {string} name event name (newDay, newMonth or newYear)
 * @param {Object} data event payload
 */
export function emitCalendarEvent(state, name, data) {
  state.onEvent?.(name, data);
}
