#include "scenario/SavedGameIo.h"
#include <string.h>

static int32_t RawRead(void *data,int32_t file,void *out,uint32_t bytes)
{
    SavedGameIo *io=data;
    return io->external.readRaw(io->external.userData,file,out,bytes);
}
static int32_t LocalCodecRead(void *data,uint32_t file,void *out,uint32_t bytes)
{
    return RawRead(data,(int32_t)file,out,bytes);
}
static int32_t CompressedRead(void *data,int32_t file,void *out,uint32_t bytes)
{
    SavedGameIo *io=data;
    return (int32_t)CompressedChunkRead(&io->compressed,
        (uint32_t)file,out,bytes);
}
static void *Allocate(void *data,uint32_t bytes)
{
    SavedGameIo *io=data;
    return io->external.allocate(io->external.userData,bytes);
}
static void Release(void *data,void *allocation)
{
    SavedGameIo *io=data;
    io->external.free(io->external.userData,allocation);
}
static void Message(void *data,int32_t group,int32_t id)
{
    SavedGameIo *io=data;
    io->external.setMessage(io->external.userData,group,id);
}
static void SecondaryMessage(void *data,int32_t group,int32_t id)
{
    SavedGameIo *io=data;
    io->external.setSecondaryMessage(io->external.userData,group,id);
}
static void error(void *data,const char *title,const char *body,int32_t argument)
{
    SavedGameIo *io=data;
    io->external.showError(io->external.userData,title,body,argument);
}
void SavedGameIoBind(SavedGameIo *io,
    SavedGameReadContext *read,void *const destinations[SavedSceneChunks],
    const ChunkMigrationRecord *messages,
    const ChunkMigrationRecord *events,
    const ChunkIoContext *external,
    const CompressedChunkState *compressed)
{
    io->external=*external;
    io->chunks=*external;
    io->chunks.storedDescriptors=io->stored;
    io->chunks.storedDescriptorStorage=io->stored;
    io->chunks.readRaw=RawRead;
    io->chunks.readCompressed=CompressedRead;
    io->chunks.allocate=Allocate;
    io->chunks.free=Release;
    io->chunks.setMessage=Message;
    io->chunks.setSecondaryMessage=SecondaryMessage;
    io->chunks.showError=error;
    io->chunks.userData=io;
    io->compressed=*compressed;
    io->compressed.read=LocalCodecRead;
    io->compressed.readUserData=io;
    SavedGameSchemaBind(io->schema,destinations,messages,events);
    io->schema[ChunkFileVersion].destination=&io->chunks.fileVersion;
    io->schema[ChunkSchemaPresent].destination=&io->chunks.storedSchemaPresent;
    io->schema[ChunkSchema].destination=io->stored;
    read->chunkIo=&io->chunks;
    read->descriptors=io->schema;
}
