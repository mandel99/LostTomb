#pragma once

/* The advisor tabs, in the order the advisor window draws them. */
typedef enum AdvisorId {
    AdvisorNone = 0,
    AdvisorLabor = 1,
    AdvisorMilitary = 2,
    AdvisorNavy = 3,
    AdvisorPolitical = 4,
    AdvisorRatings = 5,
    AdvisorTrade = 6,
    AdvisorPopulation = 7,
    AdvisorHealth = 8,
    AdvisorEducation = 9,
    AdvisorEntertainment = 10,
    AdvisorReligion = 11,
    AdvisorFinance = 12,
    AdvisorSummary = 13,
    AdvisorMonuments = 14
} AdvisorId;
