#pragma once

#include <stdint.h>

/* Actual7999D8 pool; unrelated and overlapping uses retain their storage. */
typedef struct NativeHouseServiceRecord {
    uint8_t state,reserved001[4],houseSize;
    uint8_t reserved006[0x10-6];
    int16_t type,subtype;
    uint8_t reserved014[0x1c-0x14];
    int16_t population;
    uint8_t reserved01e[0x4e-0x1e];
    uint8_t taxCoverage,reserved04f[0x6c-0x4f];
    uint8_t juggler,musician,physician,dancer,magistrate,senet,school,library;
    uint8_t reserved074,dentist,apothecary,water,mortuary,religion[5];
    uint8_t reserved07e[8],zoo,bastFlag,reserved088[0xc2-0x88];
    uint8_t missionaryFlag,reserved0c3[0xe4-0xc3];
    int32_t crime,apothecaryHealth;
    uint8_t reserved0ec[0xfc-0xec];
    int32_t physicianHealth;
    uint8_t reserved100[8];
} NativeHouseServiceRecord;

/* View beginning70CE0C, advancing by the actual88-byte model stride. */
typedef struct HouseServiceModel {
    int32_t minimumCrime;
    uint8_t reserved004[8];
    int32_t taxMetric;
    uint8_t reserved010[88-16];
} HouseServiceModel;

typedef struct HouseServiceContext {
    volatile NativeHouseServiceRecord *buildings;   /* 0x007999D8 */
    const volatile int16_t *buildingGrid;                 /* 0x00B4E6FC */
    const volatile HouseServiceModel *models;       /* 0x0070CE0C */
    const volatile int32_t *mapWidth,*mapHeight;         /* 0x00BCA2D0/D4 */
    const volatile uint32_t *gridBase;                    /* 0x00BCA2D8 */
    volatile uint32_t *row,*column,*cursor;                /* 0x00D3B4E0/E4, 0x00BC9768 */
    const volatile int32_t *waterServiceBlocked;         /* 0x0078D7B0 */
    volatile int32_t *maximumCrime,*maximumTaxMetric;   /* 0x009AB9DC/E8 */
    const struct HouseEconomyContext *marketContext;
} HouseServiceContext;

int32_t HouseServiceJuggler(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceMusician(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceDancer(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceSenet(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceZoo(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceSchool(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceLibrary(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceDentist(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServicePhysician(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceApothecary(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceMortuary(const HouseServiceContext *c,int32_t x,int32_t y);
uint32_t HouseServiceApothecaryHealth(const HouseServiceContext *c,int32_t x,int32_t y,int32_t amount);
void HouseServicePhysicianHealth(const HouseServiceContext *c,int32_t x,int32_t y,int32_t amount);
uint32_t HouseServiceBast(const HouseServiceContext *c,int32_t x,int32_t y);
void HouseServiceCrime(const HouseServiceContext *c,int32_t x,int32_t y,int32_t amount);
int32_t HouseServiceWater(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceReligion(const HouseServiceContext *c,int32_t x,int32_t y,int32_t deity);
void HouseServiceMagistrate(const HouseServiceContext *c,int32_t x,int32_t y);
uint32_t HouseServiceMissionary(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceLaborSeeker(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceTax(const HouseServiceContext *c,int32_t x,int32_t y);
int32_t HouseServiceMarket(const HouseServiceContext *c,int32_t market,int32_t x,int32_t y);
