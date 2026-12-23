/* Pyramid construction: site levelling, block placement and ramps. */
#include "monuments/PyramidConstruction.h"
#include "building/BuildingTypeIds.h"
#include "map/TerrainFlags.h"

#include "monuments/PyramidTileQuery.h"
#include "monuments/PyramidWorkQueries.h"
#include "monuments/Stages.h"
#include "building/BuildingStateIds.h"
#include "monuments/Definitions.h"

enum {
    
    Records = 4000,
    PrepDone = 0x0f,
    Far = 99999,
    Grid = 0xe4,
    LevelledTerrain = TerrainFlagMonumentSite | TerrainFlagBuilding
};

static BuildingRecord *Bld(PyramidConstructionContext *c, int32_t id)
{
    return &c->summary->buildings[id];
}

static int32_t Style(const PyramidConstructionContext *c)
{
    return *c->summary->style;
}

static int32_t PartCount(const PyramidConstructionContext *c, uint8_t variant)
{
    return Style(c) == PyramidStyleMastaba ? c->summary->mastabaPartCounts[variant]
                                     : c->summary->partCounts[variant];
}

static int32_t WorkerSlot(PyramidConstructionContext *c, int32_t part)
{
    return PyramidAvailableWorkerSlot(c->summary->buildings, part,
        (uint32_t)Style(c), c->summary->descriptorCounts, c->summary->descriptors);
}

static void LevelTileImage(PyramidConstructionContext *c, int32_t tile, int32_t base)
{
    c->terrain[tile] = LevelledTerrain;
    c->tileImages[tile] = (uint32_t)(c->tileRandom[tile] & 7u) + (uint32_t)base;
}

/* 0x004EE5D0 */
void PyramidStartBlockPhase(PyramidConstructionContext *c, int32_t root)
{
    const int32_t currentStyle = Style(c);
    const uint8_t variant = Bld(c, root)->pyramidSizeVariant;

    for (int32_t i = 0;; ++i) {
        const int32_t count = currentStyle == PyramidStyleMastaba ?
            c->summary->mastabaPartCounts[variant] : c->summary->partCounts[variant];
        if (count <= i) {
            break;
        }
        Bld(c, root + i)->pyramidWorkPhase = 0;
    }
    PyramidRefreshPartImages(c->images, root);
}

/* 0x004EE630: start block placement once every part's site is levelled. */
void PyramidCheckSitePrepared(PyramidConstructionContext *c, int32_t root)
{
    for (int32_t i = 0;; ++i) {
        const BuildingRecord *b = Bld(c, root + i);

        if (PartCount(c, Bld(c, root)->pyramidSizeVariant) <= i) {
            PyramidStartBlockPhase(c, root);
            return;
        }
        if (Style(c) == PyramidStyleMastaba) {
            if (b->pyramidWorkPhase < 5 || b->pyramidPrepMask < PrepDone) {
                return;
            }
        } else if (i < 4) {
            if (b->pyramidWorkPhase < 11) {
                return;
            }
        } else if (b->pyramidWorkPhase < 10 || b->pyramidPrepMask < PrepDone) {
            return;
        }
    }
}

/* 0x004EF200: raise the part's ramp when the block level reaches a ramp entry. */
void PyramidBuildRamp(PyramidConstructionContext *c, int32_t part)
{
    BuildingRecord *b = Bld(c, part);
    const uint8_t variant = b->pyramidSizeVariant;
    int32_t height = 0, link = 0, first = 0, n;

    if (Style(c) == PyramidStyleMastaba || WorkerSlot(c, part) == 0) {
        return;
    }
    n = c->rampCounts[variant];
    for (int32_t k = 0; k < n; ++k) {
        const PyramidRampEntry *e = &c->ramps[variant][k];
        const int32_t level = b->pyramidWorkColumn + b->pyramidWorkRow * 6;

        if (b->subtype != e->part) {
            continue;
        }
        if (e->firstHeight < 1 || level < e->firstHeight || b->pyramidRamp1Height != 0) {
            if (e->secondHeight > 0 && e->secondHeight <= level && b->pyramidRamp2Height == 0) {
                link = e->secondLink;
                b->pyramidRamp2Height = (uint8_t)e->secondHeight;
                first = 0;
                height = e->secondHeight;
            }
        } else {
            link = e->firstLink;
            b->pyramidRamp1Height = (uint8_t)e->firstHeight;
            first = 1;
            height = e->firstHeight;
        }
        if (height != 0) {
            const int32_t rotation = *c->viewOrientation / 2;
            PyramidUpdatePieceImage(c->images, part, rotation, variant);
            if (Style(c) != 3 || link == 0) {
                return;
            }
            link += part - b->subtype;
            if (first) {
                Bld(c, link)->pyramidRamp1Height = (uint8_t)height;
            } else {
                Bld(c, link)->pyramidRamp2Height = (uint8_t)height;
            }
            PyramidUpdatePieceImage(c->images, link, rotation, variant);
            return;
        }
    }
}

/* 0x004F31F0: one block placed (phase 0) or removed (phase 1) on a part. */
void PyramidAddBlock(PyramidConstructionContext *c, int32_t part)
{
    BuildingRecord *b = Bld(c, part);
    const int32_t rootId = part - b->subtype;
    BuildingRecord *root = Bld(c, rootId);
    const uint8_t variant = root->pyramidSizeVariant;
    const int32_t currentStyle = Style(c);

    --root->monumentRemainingBlocks;
    if (b->pyramidWorkPhase == 0) {
        const uint8_t column = ++b->pyramidWorkColumn;
        int32_t limit;

        if (currentStyle == 1) {
            limit = c->stepFlags[variant * 6u + b->pyramidWorkRow] != 0 ? 3 : 6;
        } else if (currentStyle == PyramidStyleMastaba && rootId == part) {
            limit = 1;
        } else {
            limit = 6;
        }
        if (limit <= column) {
            if (b->pyramidWorkRow < b->pyramidTargetLayers) {
                if (limit < column) {
                    ++b->pyramidWorkRow;
                    b->pyramidWorkColumn = 1;
                }
            } else {
                b->pyramidWorkPhase = 1;
                b->pyramidWorkColumn = (uint8_t)(limit < 1 ? 1 : limit);
            }
        }
    } else {
        --b->pyramidWorkColumn;
        if (b->pyramidWorkColumn < b->pyramidRamp1Height) {
            b->pyramidRamp1Height = 0;
        }
        if (b->pyramidWorkColumn < b->pyramidRamp2Height) {
            b->pyramidRamp2Height = 0;
        }
    }
    if (root->monumentRemainingBlocks == 0) {
        PyramidUpdateAuxiliaryReservation(c->demolition, rootId, 0);
    }
    if (Style(c) == 3 && root->monumentRemainingBlocks == 0) {
        const int32_t count = c->summary->partCounts[variant]; /* regular table, as natively */
        for (int32_t i = 0; i < count; ++i) {
            BuildingRecord *p = Bld(c, rootId + i);
            if (p->pyramidRamp1Height != 0 || p->pyramidRamp2Height != 0) {
                p->pyramidRamp1Height = 0;
                p->pyramidRamp2Height = 0;
            }
        }
    }
}

static int32_t Square(int32_t v)
{
    return v * v;
}

/* 0x004F3370: choose the next corner tile to level (lowest stage, then distance). */
uint8_t PyramidFindLevelTile(PyramidConstructionContext *c, int32_t root,
    int32_t *x, int32_t *y, uint8_t checkWorkers)
{
    const BuildingRecord *r = Bld(c, root);
    const uint8_t variant = r->pyramidSizeVariant;
    const BuildingRecord *far = Bld(c, c->farPartOffsets[variant] + root);
    const int32_t stageLimit = Style(c) != PyramidStyleMastaba ? 10 : 5;
    int32_t bestPart = 0, bestStage = 0, bestDistance = Far;
    int busy = 0;

    for (int32_t part = root;; ++part) {
        const BuildingRecord *b = Bld(c, part);
        int32_t stage, mask;

        if (PartCount(c, variant) + root <= part) {
            if (bestPart != 0) {
                return 1;
            }
            if (!busy && Style(c) != PyramidStyleMastaba && r->pyramidWorkPhase == 10 &&
                    r->pyramidPrepMask == PrepDone) {
                if (checkWorkers != 0) {
                    for (int32_t k = 0; k < 4; ++k) {
                        if (Bld(c, root + k)->pyramidWorkerId > 0 &&
                                PyramidWorkerClaimActive(c->summary, root + k) != 0) {
                            return 0;
                        }
                    }
                }
                *x = r->x + 1;
                *y = r->y + 1;
                return 1;
            }
            return 0;
        }
        if (checkWorkers != 0 && b->pyramidWorkerId >= 1 &&
                PyramidWorkerClaimActive(c->summary, part) != 0) {
            busy = 1;
            continue;
        }
        stage = b->pyramidWorkPhase;
        if (stage == 3) {
            stage = 4;
        }
        mask = b->pyramidPrepMask;
        if (mask == PrepDone) {
            mask = 0;
            stage = PyramidLevelStageNext(stage);
        }
        if (stage > stageLimit) {
            continue;
        }
        {
            int32_t localBest = Far, localX = 0, localY = 0;
            for (int32_t k = 0; k < 4; ++k) {
                int32_t tx, ty, mode, distance;
                if ((mask & (1 << k)) != 0) {
                    continue;
                }
                tx = b->x + c->cornerDx[k];
                ty = b->y + c->cornerDy[k];
                mode = c->stageDistanceMode[stage];
                if (mode == 0) {
                    distance = Square(ty - r->y) + Square(tx - r->x);
                } else if (mode == 1) {
                    distance = Square(ty - far->y) + Square(tx - far->x);
                } else if (mode == 2) {
                    distance = (1000 - Square(ty - far->y)) - Square(tx - far->x);
                } else {
                    distance = Far;
                }
                if (distance < localBest) {
                    localBest = distance;
                    localX = tx;
                    localY = ty;
                }
            }
            if (bestPart == 0 || (stage == bestStage ? localBest < bestDistance : stage < bestStage)) {
                bestDistance = localBest;
                *x = localX;
                *y = localY;
                bestPart = part;
                bestStage = stage;
            }
        }
    }
}

/* 0x004F3690: level one corner tile; returns the part id or 0. */
int32_t PyramidLevelTile(PyramidConstructionContext *c, int32_t x, int32_t y)
{
    const int32_t tile = *c->gridStart + y * Grid + x;
    const int32_t part = c->summary->tileBuildingIds[tile];
    BuildingRecord *b = Bld(c, part);
    uint8_t bit = 0;

    for (int32_t k = 0; k < 4; ++k) {
        if (b->gridOffset + c->cornerOffsets[k] == tile) {
            bit = (uint8_t)(1u << k);
            break;
        }
    }
    if (b->pyramidPrepMask == PrepDone) {
        const uint8_t phase = b->pyramidWorkPhase;
        if (phase < 10) {
            const uint8_t next = (uint8_t)PyramidLevelStageNext(phase);
            b->pyramidWorkPhase = next;
            if (next == 5) {
                bit = PrepDone;
            }
            b->pyramidPrepMask = bit;
        } else {
            if (b->subtype != 0) {
                return 0;
            }
            if (phase + 1 < 12) {
                for (int32_t k = 0; k < 4; ++k) {
                    Bld(c, part + k)->pyramidWorkPhase = (uint8_t)(phase + 1);
                    Bld(c, part + k)->pyramidPrepMask = PrepDone;
                }
                PyramidRefreshPartImages(c->images, part);
                PyramidCheckSitePrepared(c, part);
                return part;
            }
        }
    } else {
        const int32_t base = *c->groundImageBase;
        if (b->pyramidWorkPhase == 5) {
            bit = PrepDone;
        }
        b->pyramidPrepMask |= bit;
        if (b->pyramidWorkPhase == 3) {
            b->pyramidWorkPhase = 4;
            for (int32_t k = 0; k < 4; ++k) {
                LevelTileImage(c, b->gridOffset + c->cornerOffsets[k], base);
            }
        }
    }
    if (b->pyramidWorkPhase < 5) {
        LevelTileImage(c, tile, *c->groundImageBase);
    }
    PyramidCheckSitePrepared(c, part - b->subtype);
    PyramidRefreshPartImages(c->images, part - b->subtype);
    return part;
}

/* 0x004F3850 */
uint8_t PyramidLevelOneTile(PyramidConstructionContext *c, int32_t root)
{
    int32_t x, y;

    if (PyramidFindLevelTile(c, root, &x, &y, 0) != 0) {
        (void)PyramidLevelTile(c, x, y);
        return 1;
    }
    return 0;
}

static void PlaceComplexTemple(PyramidConstructionContext *c, const BuildingRecord *b)
{
    const uint8_t variant = b->pyramidSizeVariant;
    int32_t relative, x, y, building;
    const uint32_t player = *c->currentPlayer;

    if (!PyramidHasComplexTemple(Style(c), c->complexTempleByVariant, variant)) {
        return;
    }
    relative = (c->variantEntryOffsets[variant] + b->gridOffset) - *c->gridStart;
    PyramidMapSegmentUpdate(c->surface, relative % Grid, relative / Grid, 3, 0);
    if (*c->segmentBlocked == 0) {
        return;
    }
    x = (*c->segmentBlocked - *c->gridStart) % Grid;
    y = (*c->segmentBlocked - *c->gridStart) / Grid;
    building = BuildingAllocate(c->allocation, player, (uint32_t)*c->segmentKind, x, y, 0, 0);
    BuildingConstructionAddToMap(c->construction, *c->currentPlayer, *c->segmentKind,
        building, x, y, 2, 1, 0);
    MapRefreshChannelRegion(c->surface, 0, 0, *c->mapWidth - 1, *c->mapHeight - 1, 0);
    MapRoutingInitializeCitizen(c->routing);
    MapRoutingInitializeNoncitizen(c->routing);
}

/* 0x004F3890: advance every pyramid by one levelling or block step. */
void PyramidConstructionTick(PyramidConstructionContext *c)
{
    const int32_t rotation = *c->viewOrientation / 2;

    for (int32_t id = 1; id < Records; ++id) {
        const BuildingRecord *b = Bld(c, id);

        if (b->state != BuildingStateInUse || b->buildingType != Pyramid) {
            continue;
        }
        if (b->pyramidWorkPhase <= 1) {
            PyramidFrontierSortState *sort = c->frontierSort;

            PyramidCollectWorkPieces(c->summary->buildings, id, (uint32_t)Style(c),
                c->summary->partCounts, c->summary->mastabaPartCounts,
                c->summary->frontierParts, c->summary->frontierCount);
            /* The sort state snapshots the live globals it reads natively. */
            sort->frontierParts = c->summary->frontierParts;
            sort->frontierCount = *c->summary->frontierCount;
            sort->pyramidStyle = Style(c);
            PyramidSortWorkList(sort);
            if (*c->summary->frontierCount < 1) {
                PlaceComplexTemple(c, b);
            } else {
                const int32_t part = c->summary->frontierParts[0];
                PyramidAddBlock(c, part);
                if (WorkerSlot(c, part) != 0) {
                    PyramidBuildRamp(c, part);
                }
                PyramidUpdatePieceImage(c->images, part, rotation,
                    Bld(c, part - Bld(c, part)->subtype)->pyramidSizeVariant);
            }
        } else {
            if (PyramidLevelOneTile(c, id) == 0) {
                PyramidStartBlockPhase(c, id);
            }
            MapRoutingInitializeCitizen(c->routing);
        }
        id += PartCount(c, b->pyramidSizeVariant) - 1;
    }
}
