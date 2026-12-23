/**
 * Reasons the advisors give (native CityRatingsAdvisorReasons, game/city/AdvisorReasons.c, a step of AdvisorsInitialize):
 * why immigration stopped, from the cause that lowers the mood most, and which service the houses miss most for the health,
 * education, entertainment and religion advisors.
 */

/** No-immigration cause by low mood cause none, food, jobs, taxes, wages and slums (native switch; 5 for none). */
const IMMIGRATION_CAUSE_BY_MOOD = Object.freeze([5, 2, 1, 3, 0, 4]);
/** No-immigration cause of a mood cause outside the table (native default). */
const IMMIGRATION_CAUSE_OTHER = 5;

/** Health demand values (native healthDemand). */
const HealthDemand = Object.freeze({ none: 0, courthouse: 1, dentist: 2, health: 3, anyCourthouse: 4 });
/** Education demand values (native educationDemand). */
const EducationDemand = Object.freeze({ none: 0, more: 1, basic: 2, both: 3 });
/** Entertainment demand values (native entertainmentDemand). */
const EntertainmentDemand = Object.freeze({ none: 0, more: 1, any: 2 });
/** Religion demand values (native religionDemand). */
const ReligionDemand = Object.freeze({ none: 0, first: 1, second: 2, third: 3 });

/**
 * Sets the advisor reasons of the city record from its mood cause and house demand counters.
 * @param {Object} city city record
 * @returns {void}
 */
export function updateAdvisorReasons(city) {
  const value = (name) => city[name] ?? 0;
  city.migrationReason = IMMIGRATION_CAUSE_BY_MOOD[value("sentimentLowMoodCause")] ?? IMMIGRATION_CAUSE_OTHER;

  let health = HealthDemand.none;
  let largest = 0;
  const courthouse = value("housesMissingCourthouse");
  const anyCourthouse = value("housesMissingAnyCourthouse");
  if (courthouse > 0 || anyCourthouse > 0) {
    if (courthouse < anyCourthouse) {
      health = HealthDemand.anyCourthouse;
      largest = anyCourthouse;
    } else {
      health = HealthDemand.courthouse;
      largest = courthouse;
    }
  }
  if (largest < value("housesMissingDentist")) {
    health = HealthDemand.dentist;
    largest = value("housesMissingDentist");
  }
  if (largest < value("housesMissingHealth")) health = HealthDemand.health;
  city.healthDemand = health;

  const basic = value("housesMissingEducation");
  const more = value("housesMissingMoreEducation");
  if (basic < more) city.educationDemand = EducationDemand.more;
  else if (more < basic) city.educationDemand = EducationDemand.basic;
  else city.educationDemand = more !== 0 || basic !== 0 ? EducationDemand.both : EducationDemand.none;

  const moreShows = value("housesMissingMoreEntertainment");
  if (moreShows < value("housesMissingEntertainment")) city.entertainmentDemand = EntertainmentDemand.more;
  else city.entertainmentDemand = moreShows !== 0 ? EntertainmentDemand.any : EntertainmentDemand.none;

  let religion = ReligionDemand.none;
  largest = 0;
  if (value("housesMissingReligion") > 0) {
    religion = ReligionDemand.first;
    largest = value("housesMissingReligion");
  }
  if (largest < value("housesMissingSecondReligion")) {
    religion = ReligionDemand.second;
    largest = value("housesMissingSecondReligion");
  }
  if (largest < value("housesMissingThirdReligion")) religion = ReligionDemand.third;
  city.religionDemand = religion;
}
