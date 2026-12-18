/* skybox generator */

#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>

#include "sm64tools/n64graphics.h"
#include "sm64tools/utils.h"

#define SKYCONV_ENCODING ENCODING_U8

typedef struct {
    rgba *px;
    bool useless;
    unsigned int pos;
} TextureTile;

typedef enum {
    InvalidType = -1,
    Skybox,
    Cake,
    CakeEU,
    CakeCN,
} ImageType;

typedef enum {
    InvalidMode = -1,
    Combine,
    Split
} OperationMode;

typedef struct {
    int imageWidth, imageHeight;
    int tileWidth, tileHeight;
} ImageDimensions;

typedef struct {
    ImageDimensions normal;
    ImageDimensions expanded;
    int numCols, numRows;
    bool wrapX;
    bool optimizePositions;
} ImageProps;

static const ImageProps IMAGE_PROPERTIES[] = {
    [Skybox] = {
        .normal            = {248, 248, 31, 31},
        .expanded          = {256, 256, 32, 32},
        .numCols           = 8,
        .numRows           = 8,
        .wrapX             = true,
        .optimizePositions = true,
    },
    [Cake] = {
        .normal            = {316, 228, 63, 29},
        .expanded          = {320, 240, 64, 30},
        .numCols           = 5,
        .numRows           = 8,
        .wrapX             = false,
        .optimizePositions = false,
    },
    [CakeEU] = {
        .normal            = {320, 224, 64, 32},
        .expanded          = {320, 224, 64, 32},
        .numCols           = 5,
        .numRows           = 7,
        .wrapX             = false,
        .optimizePositions = false,
    },
    [CakeCN] = {
        .normal            = {316, 228, 63, 29},
        .expanded          = {320, 240, 64, 30},
        .numCols           = 5,
        .numRows           = 8,
        .wrapX             = false,
        .optimizePositions = false,
    },
};

typedef struct {
    int cols, rows;
} TableDimension;

static const TableDimension TABLE_DIMENSIONS[] = {
    [Skybox]   = {10, 8},
    [Cake]     = {5,  8},
    [CakeEU]   = {5,  7},
    [CakeCN]   = {5,  8},
};

TextureTile *tiles;
ImageType type = InvalidType;
OperationMode mode = InvalidMode;
char *programName;
char *input, *output;
char *writeDir;
char skyboxName[256];
bool expanded = false;
bool writeTiles = false;
bool writeDl = false;

static void allocate_tiles() {
    const ImageProps props = IMAGE_PROPERTIES[type];
    int tileWidth = props.expanded.tileWidth;
    int tileHeight = props.expanded.tileHeight;
    int numRows = props.numRows;
    int numCols = props.numCols;

    int tileSize = tileWidth * tileHeight * sizeof(rgba);
    int totalSize = numRows * numCols * tileSize;
    tiles = calloc(1, numRows * numCols * sizeof(TextureTile));
    rgba *tileData = calloc(1, totalSize);
    for (int row = 0; row < numRows; ++row) {
        for (int col = 0; col < numCols; ++col) {
            tiles[row * numCols + col].px = (tileData + (row * numCols + col) * (tileWidth * tileHeight));
        }
    }
}

static void free_tiles() {
    free(tiles->px);
    free(tiles);
}

static void split_tile(int col, int row, rgba *image, bool isExpanded) {
    const ImageProps props = IMAGE_PROPERTIES[type];
    const ImageDimensions dims = isExpanded ? props.expanded : props.normal;
    int tileWidth = dims.tileWidth;
    int tileHeight = dims.tileHeight;
    int imageWidth = dims.imageWidth;
    int imageHeight = dims.imageHeight;
    int numCols = props.numCols;

    int expandedWidth = props.expanded.tileWidth;

    rgba black = {0, 0, 0, 0};

    for (int y = 0; y < tileHeight; y++) {
        for (int x = 0; x < tileWidth; x++) {
            int ny = row * tileHeight + y;
            int nx = col * tileWidth + x;
            if (nx < imageWidth && ny < imageHeight) {
                tiles[row * numCols + col].px[y * expandedWidth + x] = image[(ny * imageWidth + nx)];
            } else {
                tiles[row * numCols + col].px[y * expandedWidth + x] = black;
            }
        }
    }
}

static void expand_tiles() {
    const ImageProps props = IMAGE_PROPERTIES[type];
    int numRows = props.numRows;
    int numCols = props.numCols;
    int tileWidth = props.expanded.tileWidth;
    int tileHeight = props.expanded.tileHeight;

    // If the image type wraps,
    // Copy each tile's left edge to the previous tile's right edge
    // Each tile's height is still tileHeight - 1
    if (props.wrapX) {
        for (int row = 0; row < numRows; ++row) {
            for (int col = 0; col < numCols; ++col) {
                int nextCol = (col + 1) % numCols;
                for (int y = 0; y < (tileHeight - 1); ++y) {
                    tiles[row * numCols + col].px[(tileWidth - 1) + y * tileWidth] = tiles[row * numCols + nextCol].px[y * tileWidth];
                }
            }
        }
    } else {
        // Don't wrap, copy the second to last column instead.
        for (int row = 0; row < numRows; ++row) {
            for (int col = 0; col < numCols - 1; ++col) {
                int nextCol = (col + 1) % numCols;
                for (int y = 0; y < (tileHeight - 1); ++y) {
                    tiles[row * numCols + col].px[(tileWidth - 1) + y * tileWidth] = tiles[row * numCols + nextCol].px[y * tileWidth];
                }
            }
            for (int y = 0; y < (tileHeight - 1); ++y) {
                tiles[row * numCols + (numCols - 1)].px[(tileWidth - 1) + y * tileWidth] = tiles[row * numCols + (numCols - 1)].px[(tileWidth - 2) + y * tileWidth];
            }
        }
    }

    // Copy each tile's top edge to the previous tile's bottom edge, EXCEPT for the bottom row, which
    // just duplicates its second-to-last row
    for (int row = 0; row < numRows; ++row) {
        if (row < numRows - 1) {
            for (int col = 0; col < numCols; ++col) {
                int nextRow = (row + 1) % numRows;
                for (int x = 0; x < tileWidth; ++x) {
                    tiles[row * numCols + col].px[x + (tileHeight - 1) * tileWidth] = tiles[nextRow * numCols + col].px[x];
                }
            }
        }
        // For the last row of tiles, duplicate each one's second to last row
        else {
            for (int col = 0; col < numCols; ++col) {
                for (int x = 0; x < tileWidth; ++x) {
                    tiles[row * numCols + col].px[x + (tileHeight - 1) * tileWidth] = tiles[row * numCols + col].px[x + (tileHeight - 2) * tileWidth];
                }
            }
        }
    }
}

static void init_tiles(rgba *image, bool isExpanded) {
    const ImageProps props = IMAGE_PROPERTIES[type];

    for (int row = 0; row < props.numRows; row++) {
        for (int col = 0; col < props.numCols; col++) {
            split_tile(col, row, image, isExpanded);
        }
    }

    // Expand the tiles to their full size
    if (!isExpanded) {
        expand_tiles();
    }
}

static void assign_tile_positions() {
    const ImageProps props = IMAGE_PROPERTIES[type];
    const size_t TILE_SIZE = props.expanded.tileWidth * props.expanded.tileHeight * sizeof(rgba);

    unsigned int newPos = 0;
    for (int i = 0; i < props.numRows * props.numCols; i++) {
        if (props.optimizePositions) {
            for (int j = 0; j < i; j++) {
                if (!tiles[j].useless && memcmp(tiles[j].px, tiles[i].px, TILE_SIZE) == 0) {
                    tiles[i].useless = true;
                    tiles[i].pos = j;
                    break;
                }
            }
        }

        if (!tiles[i].useless) {
            tiles[i].pos = newPos;
            newPos++;
        }
    }
}

/* write pngs to disc */
static void write_tiles() {
    const ImageProps props = IMAGE_PROPERTIES[type];
    char buffer[4096];

    sprintf(buffer, "%s/", writeDir);

    switch (type) {
        case Skybox:
            strcat(buffer, skyboxName);
            break;
        case Cake:
            strcat(buffer, "cake");
            break;
        case CakeEU:
            strcat(buffer, "cake_eu");
            break;
        case CakeCN:
            strcat(buffer, "cake_cn");
            break;
        default:
            exit(EXIT_FAILURE);
            break;
    }

    size_t dirLength = strlen(buffer);
    char *filename = buffer + dirLength;
    for (int i = 0; i < props.numRows * props.numCols; i++) {
        if (!tiles[i].useless) {
            *filename = 0;
            snprintf(filename, sizeof(buffer) - dirLength, ".%d.rgba16.png", tiles[i].pos);
            rgba2png(buffer, tiles[i].px, props.expanded.tileWidth, props.expanded.tileHeight);
        }
    }
}

static unsigned int get_index(TextureTile *t, unsigned int i) {
    if (t[i].useless) {
        i = t[i].pos;
    }
    return t[i].pos;
}

static void print_raw_data(FILE *cFile, TextureTile *tile) {
    const ImageProps props = IMAGE_PROPERTIES[type];
    int tileWidth = props.expanded.tileWidth;
    int tileHeight = props.expanded.tileHeight;
    uint8_t *raw = malloc(tileWidth * tileHeight * 2);
    int size = rgba2raw(raw, tile->px, tileWidth, tileHeight, 16);
    fprint_write_output(cFile, SKYCONV_ENCODING, raw, size);
    free(raw);
}

static void write_skybox_c() { /* write c data to disc */
    const ImageProps props = IMAGE_PROPERTIES[type];

    char fBuffer[4096] = "";
    FILE *cFile;

    sprintf(fBuffer, "%s/%s_skybox.c", output, skyboxName);
    cFile = fopen(fBuffer, "w"); /* reset file */

    /* setup C file */
    if (cFile == NULL) {
        fprintf(stderr, "err: Could not open %s\n", fBuffer);
        exit(EXIT_FAILURE);
    }

    fprintf(cFile, "#include \"types.h\"\n\n#include \"make_const_nonconst.h\"\n\n");

    for (int i = 0; i < props.numRows * props.numCols; i++) {
        if (!tiles[i].useless) {
            fprintf(cFile, "ALIGNED8 static const Texture %s_skybox_texture_%05X[] = {\n", skyboxName, tiles[i].pos);

            print_raw_data(cFile, &tiles[i]);

            fputs("};\n\n", cFile);
        }
    }

    fprintf(cFile, "const Texture *const %s_skybox_ptrlist[] = {\n", skyboxName);

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 10; col++) {
            fprintf(cFile, "%s_skybox_texture_%05X,\n", skyboxName, get_index(tiles, row * 8 + (col % 8)));
        }
    }

    fputs("};\n\n", cFile);
    fclose(cFile);
}

static void write_cake_dl(FILE *cFile, int numTiles) {
    int tileWidth = IMAGE_PROPERTIES[type].expanded.tileWidth;
    int tileHeight = IMAGE_PROPERTIES[type].expanded.tileHeight;

    fprintf(cFile, "const Gfx dl_cake_end_screen[] = {\n");
    fprintf(cFile, "gsDPPipeSync(),\n");
    fprintf(cFile, "gsDPSetCycleType(G_CYC_COPY),\n");
    fprintf(cFile, "gsDPSetTexturePersp(G_TP_NONE),\n");
    fprintf(cFile, "gsDPSetRenderMode(G_RM_NOOP, G_RM_NOOP2),\n");
    fprintf(cFile, "gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOLOD, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOLOD),\n");
    fprintf(cFile, "gsDPTileSync(),\n");
    fprintf(cFile, "gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, 5, G_TX_NOLOD, G_TX_CLAMP, 6, G_TX_NOLOD),\n");
    fprintf(cFile, "gsDPSetTileSize(0, 0, 0, (64 - 1) << G_TEXTURE_IMAGE_FRAC, (32 - 1) << G_TEXTURE_IMAGE_FRAC),\n");

    for (int i = 0; i < numTiles; ++i) {
        int xPos = i % 5;
        int yPos = i / 5;
        fprintf(cFile, "gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, cake_end_texture_eu_%d),\n", i);
        fprintf(cFile, "gsDPLoadSync(),\n");
        fprintf(cFile, "gsDPLoadBlock(G_TX_LOADTILE, 0, 0, 64 * 32 - 1, CALC_DXT(64, G_IM_SIZ_16b_BYTES)),\n");
        fprintf(cFile, "gsSPTextureRectangle(%d << 2, %d << 2, %d << 2, %d << 2, G_TX_RENDERTILE, 0, 0, 4 << 10, 1 << 10),\n",
                xPos * tileWidth, 8 + yPos * tileHeight, (xPos + 1) * tileWidth - 1, 8 + (yPos + 1) * tileHeight - 1);
    }

    fprintf(cFile, "gsSPEndDisplayList(),\n");
    fprintf(cFile, "};\n\n");
}

/**
 * Write vertex and F3D data for non-EU cake image.
 * Makes it easier to support custom tile dimensions that fix artifacts in non-EU versions.
 */
static void write_fixed_dl(FILE *cFile, int numTiles) {
    int tileWidth = IMAGE_PROPERTIES[type].expanded.tileWidth;
    int tileHeight = IMAGE_PROPERTIES[type].expanded.tileHeight;
    int imageHeight = IMAGE_PROPERTIES[type].expanded.imageHeight;

    for (int i = 0; i < numTiles; ++i) {
        int xPos = i % TABLE_DIMENSIONS[type].cols;
        int yPos = i / TABLE_DIMENSIONS[type].cols;
        fprintf(cFile, "static const Vtx cake_end_vertex_%d[] = {\n", i);
        fprintf(cFile, "{{{%d, %d, -1}, 0, {      0, %d << 5}, {0xff, 0xff, 0xff, 0xff}}},\n",
                xPos * tileWidth, imageHeight - (yPos + 1) * tileHeight, tileHeight - 1);
        fprintf(cFile, "{{{%d, %d, -1}, 0, {   %d << 5, %d << 5}, {0xff, 0xff, 0xff, 0xff}}},\n",
                (xPos + 1) * tileWidth, imageHeight - (yPos + 1) * tileHeight, tileWidth - 1, tileHeight - 1);
        fprintf(cFile, "{{{%d, %d, -1}, 0, {   %d << 5,   0}, {0xff, 0xff, 0xff, 0xff}}},\n",
                (xPos + 1) * tileWidth, imageHeight - (yPos) * tileHeight, tileWidth - 1);
        fprintf(cFile, "{{{%d, %d, -1}, 0, {      0,   0}, {0xff, 0xff, 0xff, 0xff}}},\n",
                xPos * tileWidth, imageHeight - (yPos) * tileHeight);
        fputs("};\n\n", cFile);
    }

    // Cake dl start
    fprintf(cFile, "const Gfx dl_cake_end_screen[] = {\n");
    fprintf(cFile, "gsDPPipeSync(),\n");
    fprintf(cFile, "gsDPSetCombineMode(G_CC_DECALRGB, G_CC_DECALRGB),\n");
    fprintf(cFile, "gsDPSetRenderMode(G_RM_AA_OPA_SURF, G_RM_AA_OPA_SURF2),\n");
    fprintf(cFile, "gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),\n");

    int masks = ceil(log2(tileWidth));
    int maskt = ceil(log2(tileHeight)) + 1;

    // Vertex data for each tile
    for (int i = 0; i < numTiles; ++i) {
        fprintf(cFile, "gsDPLoadTextureBlock(&cake_end_texture_data[%d], G_IM_FMT_RGBA, G_IM_SIZ_16b, %d, %d, 0, G_TX_CLAMP, G_TX_CLAMP, %d, %d, G_TX_NOLOD, G_TX_NOLOD),\n",
                i * tileWidth * tileHeight * 2, tileWidth, tileHeight, masks, maskt);
        fprintf(cFile, "gsSPVertex(cake_end_vertex_%d, 4, 0),\n", i);
        fprintf(cFile, "gsSP2Triangles( 0,  1,  2, 0x0,  0,  2,  3, 0x0),\n");
    }

    // Cake dl end
    fprintf(cFile, "gsDPPipeSync(),\n");
    fprintf(cFile, "gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF),\n");
    fprintf(cFile, "gsSPSetGeometryMode(G_LIGHTING),\n");
    fprintf(cFile, "gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),\n");
    fprintf(cFile, "gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),\n");
    fprintf(cFile, "gsSPEndDisplayList(),\n");
    fprintf(cFile, "};\n\n");
}

static void write_cake_c() {
    char buffer[4096] = "";

    if (type == CakeCN) {
        sprintf(buffer, "%s/cake_cn.inc.c", output);
    } else if (type == CakeEU) {
        sprintf(buffer, "%s/cake_eu.inc.c", output);
    } else {
        sprintf(buffer, "%s/cake.inc.c", output);
    }

    FILE *cFile = fopen(buffer, "w");

    if (cFile == NULL) {
        fprintf(stderr, "err: Could not open %s\n", buffer);
        exit(EXIT_FAILURE);
    }

    int numTiles = TABLE_DIMENSIONS[type].cols * TABLE_DIMENSIONS[type].rows;
    if (type == CakeEU) {
        for (int i = 0; i < numTiles; ++i) {
            fprintf(cFile, "ALIGNED8 static const Texture cake_end_texture_eu_%d[] = {\n", i);
            print_raw_data(cFile, &tiles[i]);
            fputs("};\n\n", cFile);
        }
    } else {
        fprintf(cFile, "ALIGNED8 static const u8 cake_end_texture_data[] = {\n");
        for (int i = 0; i < numTiles; ++i) {
            print_raw_data(cFile, &tiles[i]);
            fputc(',', cFile);
            fputc('\n', cFile);
        }
        fputs("};\n\n", cFile);
    }

    if (writeDl) {
        if (type == CakeEU) {
            write_cake_dl(cFile, numTiles);
        } else {
            write_fixed_dl(cFile, numTiles);
        }
    }

    fclose(cFile);
}

// input: the skybox tiles + the table = up to 64 32x32 images (rgba16) + 80 pointers (u32)
// some pointers point to duplicate entries
static void combine_skybox(const char *input, const char *output) {
    const ImageProps props = IMAGE_PROPERTIES[type];
    int cols = props.numCols;
    int rows = props.numRows;
    int tileW = props.normal.tileWidth;
    int tileH = props.normal.tileHeight;
    int imgW = props.normal.imageWidth;
    int imgH = props.normal.imageHeight;
    int srcTW = props.expanded.tileWidth;
    int srcTH = props.expanded.tileHeight;

    int tableCols = TABLE_DIMENSIONS[type].cols;
    int tableRows = TABLE_DIMENSIONS[type].rows;

    const int srcTileSize = srcTH * srcTW * 2;
    const int tableSize = tableCols * tableRows;

    uint8_t buf[srcTileSize];
    rgba *tiles[rows * cols];
    uint32_t table[tableSize];

    FILE *file = fopen(input, "rb");
    if (!file) goto fail;

    // Determine where the tiles end and the table begins
    if (fseek(file, 0, SEEK_END)) goto fail;
    size_t fileSize = ftell(file);
    if (fileSize < (size_t)tableSize * 4) goto fail;
    rewind(file);

    size_t tableIndex = fileSize - tableSize * 4;
    if (tableIndex % srcTileSize != 0) goto fail;

    // Read all the tiles. There are at most 64 tiles before the table
    size_t tileIndex = 0;
    for (size_t pos = 0; pos < tableIndex; pos += srcTileSize) {
        if (fread(buf, sizeof(buf), 1, file) != 1) goto fail;
        tiles[tileIndex] = raw2rgba(buf, srcTW, srcTH, 16);
        tileIndex++;
    }

    if (fread(table, sizeof(table), 1, file) != 1) goto fail;

    reverse_endian((unsigned char *) table, tableSize * 4);

    uint32_t base = table[0];
    for (int i = 0; i < tableSize; i++) {
        table[i] -= base;
    }

    // Convert the 256x256 skybox to an editable 248x248 image by skipping the duplicated rows and columns
    // every 32nd column is a repeat of the 33rd, and
    // every 32nd row is a repeat of the 33rd, EXCEPT for the last row, but that only matters when
    // expanding the tiles
    rgba *combined = malloc(imgW * imgH * sizeof(rgba)); // 31x31 * numTiles;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            int index = table[i * tableCols + j] / 0x800;
            rgba *tile = tiles[index];

            for (int y = 0; y < tileH; y++) {
                for (int x = 0; x < tileW; x++) {
                    combined[(i * tileH + y) * imgW + (j * tileW + x)] = tile[y * srcTW + x];
                }
            }
        }
    }
    if (!rgba2png(output, combined, imgW, imgH)) {
        fprintf(stderr, "Failed to write skybox image.\n");
        exit(1);
    }
    return;

fail:
    fprintf(stderr, "Failed to read skybox binary.\n");
    exit(1);
}

static void combine_cakeimg(const char *input, const char *output) {
    const ImageProps props = IMAGE_PROPERTIES[type];
    int cols = props.numCols;
    int rows = props.numRows;
    int tileW = props.normal.tileWidth;
    int tileH = props.normal.tileHeight;
    int imgW = props.normal.imageWidth;
    int imgH = props.normal.imageHeight;
    int srcTW = props.expanded.tileWidth;
    int srcTH = props.expanded.tileHeight;
    uint8_t buf[srcTH * srcTW * 2];

    FILE *file = fopen(input, "rb");
    if (!file) goto fail;

    rgba *combined = calloc(imgW * imgH, sizeof(rgba));
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            // Read the full tile
            if (fread(buf, sizeof(buf), 1, file) != 1) goto fail;
            rgba *tile = raw2rgba(buf, srcTH, srcTW, 16);

            // Only write the unique parts of each tile
            for (int y = 0; y < tileH; y++) {
                for (int x = 0; x < tileW; x++) {
                    int ny = i * tileH + y;
                    int nx = j * tileW + x;
                    if (nx < imgW && ny < imgH) {
                        combined[ny * imgW + nx] = tile[y * srcTW + x];
                    }
                }
            }
        }
    }
    if (!rgba2png(output, combined, imgW, imgH)) {
        fprintf(stderr, "Failed to write cake image.\n");
        exit(1);
    }
    return;
fail:
    fprintf(stderr, "Failed to read cake binary.\n");
    exit(1);
}

// Modified from n64split
static void usage() {
    fprintf(stderr,
            "Usage: %s --type sky|cake|cake-eu|cake-cn {--combine | --split} INPUT OUTPUT\n"
            "\n"
            "Optional arguments:\n"
            " --write-tiles OUTDIR      Also create the individual tiles' PNG files\n"
            " --write-dl                Also generate the cake end screen display list\n", programName);
}

// Modified from n64split
static int parse_arguments(int argc, char *argv[]) {
    programName = argv[0];

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--combine") == 0) {
            if (++i >= argc || mode != InvalidMode) {
                goto invalid;
            }

            mode = Combine;
            input = argv[i];
            if (++i >= argc) {
                goto invalid;
            }

            output = argv[i];
        }

        if (strcmp(argv[i], "--split") == 0) {
            if (++i >= argc || mode != InvalidMode) {
                goto invalid;
            }

            mode = Split;
            input = argv[i];
            if (++i >= argc) {
                goto invalid;
            }

            output = argv[i];
        }

        if (strcmp(argv[i], "--type") == 0) {
            if (++i >= argc || type != InvalidType) {
                goto invalid;
            }

            if (strcmp(argv[i], "sky") == 0) {
                type = Skybox;
            } else if (strcmp(argv[i], "cake-cn") == 0) {
                type = CakeCN;
            } else if (strcmp(argv[i], "cake-eu") == 0) {
                type = CakeEU;
            } else if (strcmp(argv[i], "cake") == 0) {
                type = Cake;
            } else {
                fprintf(stderr, "err: Unknown image type %s.\n", argv[i]);
                goto invalid;
            }
        }

        if (strcmp(argv[i], "--write-tiles") == 0) {
            if (++i >= argc || argv[i][0] == '-') {
                goto invalid;
            }

            writeTiles = true;
            writeDir = argv[i];
        }

        if (strcmp(argv[i], "--write-dl") == 0) {
            writeDl = true;
        }
    }

    return 1;

invalid:
    usage();
    return 0;
}

static bool image_matches_dimensions(int width, int height) {
    const ImageProps props = IMAGE_PROPERTIES[type];

    if (width == props.expanded.imageWidth && height == props.expanded.imageHeight) {
        expanded = true;
        return true;
    }

    if (width == props.normal.imageWidth && height == props.normal.imageHeight) {
        expanded = false;
        return true;
    }

    if (type != CakeEU) {
        fprintf(stderr, "err: That type of image must be either %d x %d or %d x %d. Yours is %d x %d.\n",
                props.normal.imageWidth, props.normal.imageHeight,
                props.expanded.imageWidth, props.expanded.imageHeight,
                width, height);
    } else {
        fprintf(stderr, "err: That type of image must be %d x %d. Yours is %d x %d.\n",
                props.expanded.imageWidth, props.expanded.imageHeight,
                width, height);
    }

    return false;
}

static void combine(const char *input, const char *output) {
    switch (type) {
        case Skybox:
            combine_skybox(input, output);
            break;

        case Cake:
        case CakeEU:
        case CakeCN:
            combine_cakeimg(input, output);
            break;

        default:
            break;
    }
}

static void split(const char *input) {
    int width, height;

    rgba *image = png2rgba(input, &width, &height);
    if (image == NULL) {
        fprintf(stderr, "err: Could not load input image %s\n", input);
        exit(EXIT_FAILURE);
    }

    if (!image_matches_dimensions(width, height)) {
        exit(EXIT_FAILURE);
    }

    allocate_tiles();

    init_tiles(image, expanded);

    assign_tile_positions();

    switch (type) {
        case Skybox:
            write_skybox_c();
            break;

        case Cake:
        case CakeEU:
        case CakeCN:
            write_cake_c();
            break;

        // Should never happen due to type being checked in parse_arguments
        default:
            exit(EXIT_FAILURE);
            break;
    }

    if (writeTiles) {
        write_tiles();
    }

    free_tiles();
    free(image);
}

int main(int argc, char *argv[]) {
    if (parse_arguments(argc, argv) == false) {
        return EXIT_FAILURE;
    }

    if (type == Skybox && mode == Split) {
        // Extract the skybox's name (ie: bbh, bidw) from the input png
        char *base = basename(input);
        strcpy(skyboxName, base);
        char *extension = strrchr(skyboxName, '.');
        if (extension) *extension = '\0';
    }

    switch (mode) {
        case Combine:
            combine(input, output);
            break;

        case Split:
            split(input);
            break;

        default:
            usage();
            return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
