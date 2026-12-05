// catalog_badges.cpp - mods\catalog_badges_steam.dll (catalog_badges_ea.dll for the EA app, catalog_badges_cc.dll for the
// Complete Collection): a small badge in the bottom-right corner of every Buy / Build mode catalog thumbnail naming where the object comes from - an expansion pack, Downloads (custom content), UserObjects or
// Seasons' ExpansionPack8. On by default (all sources); the mod options popup sets it ([catalog_badges] enabled in mods\options.ini:
// 0 off, 1 all sources, 2 the Downloads badge only).
//
// The game keeps only two bits of an object's source category, so the mod records the full one as the object folder
// adds each file's objects (ObjectFolder::AddAllSelectors, the only caller of AddSelector), and draws the badge after
// the catalog button's own foreground (ProductButton::ForegroundBlt). Maxis's own downloadable objects (the web / bonus
// objects the Legacy Collection installs into Downloads) count as the base game: no badge.
//
// Badges: mods\catalog_badges.bmp, all 13 side by side (13x13 each, 24-bit; the box in the pack's colour, a white glyph and
// its shadow baked in), decoded here and drawn 1:1, 2 px in from the thumbnail's bottom-right corner (Legacy: one texture made by the
// game's own loader; Complete Collection: copied into the button's 16-bit buffer). Without the file there are no badges.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <unordered_map>
#include "simsmod.h"
#ifndef GAME_CC
#define GAME_CC 0
#endif
#if !GAME_CC
#include <cstddef>
#include <functional>
#endif

// GAME_EA=1: the Legacy Collection from the EA app - the Steam code relinked at other addresses (game_addr_ea.h is
// generated from game_addr.h by tools/port_addrs.py); the class layouts are the same
#ifndef GAME_EA
#define GAME_EA 0
#endif
#if GAME_CC
#include "gen_sigs_cc.h"
#define GA_ADDR_FILE "game_addr_cc.h"
#define GA_O(legacy, cc) (cc)
extern "C" __declspec(dllexport) const unsigned SimsMod_Games = SIMSMOD_GAME_COMPLETE;
#elif GAME_EA
#include "gen_sigs_ea.h"
#define GA_ADDR_FILE "game_addr_ea.h"
#define GA_O(legacy, cc) (legacy)
extern "C" __declspec(dllexport) const unsigned SimsMod_Games = SIMSMOD_GAME_LEGACY_EA;
#else
#include "gen_sigs.h"
#define GA_ADDR_FILE "game_addr.h"
#define GA_O(legacy, cc) (legacy)
extern "C" __declspec(dllexport) const unsigned SimsMod_Games = SIMSMOD_GAME_LEGACY;
#endif

// ---- the exe: addresses (game_addr.h) and calls ---------------------------------------------------------------------
namespace A
{
    enum : unsigned
    {
#define GA_FN(n, va) n = va,
#include GA_ADDR_FILE
#undef GA_FN
    };
}
static unsigned g_exeBase;
static void *Va(unsigned va) { return (void *)(va - 0x400000u + g_exeBase); }
template <class R, class... T> static R Call(unsigned va, T... a) { return ((R(__cdecl *)(T...))Va(va))(a...); }
template <class R, class... T> static R ThisCall(unsigned va, const void *self, T... a)
{
    return ((R(__thiscall *)(const void *, T...))Va(va))(self, a...);
}

static const SimsLoaderApi *s_api;

// the fields used (explicit offsets; GA_O(Legacy, 2003): the 2003 Product has VC6 strings of 12 bytes)
struct cTSRect { long left, top, right, bottom; };
struct ObjSelector;
static const cTSRect &WinDrawRect(void *pWin) { return *(const cTSRect *)((char *)pWin + 0x1C); }  // cTSWin::m_rcDraw
static void *ButtonProduct(void *pBtn) { return *(void **)((char *)pBtn + GA_O(0x1E0, 0x194)); } // ProductButton::m_pProduct
static int ProductKind(void *p) { return *(int *)((char *)p + GA_O(0x3C, 0x24)); }              // 1 = an object
static ObjSelector *ProductSelector(void *p) { return *(ObjSelector **)((char *)p + GA_O(0x40, 0x28)); }
struct SelectorVec { ObjSelector **pFirst, **pLast, **pEnd; };                                  // std::vector<ObjSelector *>
static SelectorVec &FolderSelectors(void *pFolder) { return *(SelectorVec *)((char *)pFolder + 0x20); }
static unsigned SelectorGuid(ObjSelector *p) { return ThisCall<unsigned>(A::ObjSelector__GetGUID, p); }

#if GAME_CC
// the 2003 software renderer: a window paints into a 16-bit buffer (cTSWin::m_pBuffer +0x5C) at its m_rcDraw
struct cTSBuffer;
static cTSBuffer *WinBuffer(void *pWin) { return *(cTSBuffer **)((char *)pWin + 0x5C); }
template <class R, class... T> static R VCall(const void *self, int nSlot, T... a)
{
    return ((R(__thiscall *)(const void *, T...))(*(void ***)self)[nSlot])(self, a...);
}
enum { kTSLockPixels = 0x40 };
static bool BufLock(cTSBuffer *p) { return VCall<bool>(p, 8, (int)kTSLockPixels); }
static void BufUnlock(cTSBuffer *p) { VCall<bool>(p, 9, (int)kTSLockPixels); }
static unsigned short *BufBits(cTSBuffer *p) { return VCall<unsigned short *>(p, 51); }
static int BufPitch(cTSBuffer *p) { return VCall<int>(p, 52); }                                 // bytes
static const cTSRect &BufBounds(cTSBuffer *p) { return *(const cTSRect *)((char *)p + 0x14); }
static bool BufIs565(cTSBuffer *p) { return ThisCall<unsigned short>(A::cTSBuffer__MakeNativeColor, p, 0, 255, 0) == 0x07E0; }
#else
// the renderer (the same types the Seasons season icon uses)
struct TextureRef { unsigned int m_nWidth, m_nHeight; char _pad[0x38]; unsigned __int64 m_hSet; char _pad2[8]; };
static_assert(sizeof(TextureRef) == 0x50, "TextureRef");
struct ImageRes { TextureRef m_Tex; int m_nRefCount; void *m_pDevice; };
struct Float2 { float x, y; };
struct ColorBgra8888 { unsigned char b, g, r, a; };
struct TexLoadOptions                                   // 88 bytes
{
    std::function<bool(ColorBgra8888)> m_fnIsTransparentColor;
    std::function<bool(unsigned char)> m_fnIsTransparentIndex;
    unsigned char m_nSamplerIndex = 0;
    unsigned char m_bAntialiasAlphaEdge = 0;
};
static_assert(sizeof(TexLoadOptions) == 88, "TexLoadOptions");
struct ImageDataSrc                                     // 56 bytes
{
    unsigned short m_nWidth;
    unsigned short m_nHeight;
    unsigned char m_nKind;
    int m_nRowPitch;
    int m_nFormat;                                      // VkFormat
    std::function<void(const ImageDataSrc &, std::byte *, const TexLoadOptions &)> m_fnDecode;
};
static_assert(sizeof(ImageDataSrc) == 56, "ImageDataSrc");
#endif

// ---- the option ------------------------------------------------------------------------------------------------------
// [catalog_badges] enabled: 0 off, 1 every source's badge, 2 the Downloads badge only (custom content; 1 was the old "on")
enum { kBadgesOff, kBadgesAll, kBadgesDownloads };
static int s_nBadges = kBadgesAll;
static void OnOptionChanged(const char *, const char *, int nValue, void *)
{
    s_nBadges = nValue;
}

// ---- each object's source category -------------------------------------------------------------------------------------
// 0 base game, 1 people, 2 Downloads, 3 UserObjects, 4 Livin' Large ... 2048 Makin' Magic, 4096 Seasons (ExpansionPack8)
static std::unordered_map<const ObjSelector *, int> s_SourceOf;

typedef void(__thiscall *PFN_AddAllSelectors)(void *pFolder, const void *pPath, int nSourceCategory);
static PFN_AddAllSelectors o_AddAllSelectors;
static void __fastcall W_AddAllSelectors(void *pFolder, void *, const void *pPath, int nSourceCategory)
{
    size_t nBefore = FolderSelectors(pFolder).pLast - FolderSelectors(pFolder).pFirst;
    o_AddAllSelectors(pFolder, pPath, nSourceCategory);
    SelectorVec &v = FolderSelectors(pFolder);
    for (ObjSelector **p = v.pFirst + nBefore; p < v.pLast; ++p)
        s_SourceOf[*p] = nSourceCategory;
}

// Maxis's own downloadable objects (the web / bonus objects the Legacy Collection installs into Downloads, and Seasons'
// overrides of them, which keep the Maxis GUIDs) are no custom content: no "DL" badge. Only the GUIDs a Buy / Build
// catalog page shows (the product's selector: the lead OBJD of a multi-tile object).
static bool IsMaxisDownloadGuid(unsigned int nGuid)
{
    switch (nGuid)
    {
    // Downloads/BalloonArch/BalloonArch.far
    case 0xF0CE033E: /* Balloon Arch (Promotional Balloon Fence) (BalloonArch.far) */

    // Downloads/BedMMDownload/BedMMDownload.far
    case 0xC8331445: /* Bed - Magic - Download (Crimson Collection Bed) (BedMMDownload.far) */

    // Downloads/BirthdayCake/BirthdayCake.far
    case 0x813A5A6B: /* Birthday Cake - Cake (Birthday Cake) (BirthdayCake.far) */

    // Downloads/BookshelfMagic/BookshelfMagic.far
    case 0x3C6CDAD8: /* Bookshelf - Magic (MagiCo's Bookshelf of Dimensional Storage) (BookshelfMagic.far) */

    // Downloads/CClock/CClock.far
    case 0x135E770F: /* Clock - Cuckoo (Cuckoo Clock) (CClock.far) */

    // Downloads/ChairDining2AOL/ChairDining2AOL.far
    case 0x6BF6D402: /* Chair - Dining - Pressed Metal (Steeling Beauty Deck Chair) (ChairDining2AOL.far) */

    // Downloads/ChairDiningAOL/ChairDiningAOL.far
    case 0x431D46C8: /* Chair - Dining - Wicker (The Sammy SandDollar Seating Solution) (ChairDiningAOL.far) */

    // Downloads/Christmas2000/Christmas2000.far
    case 0xCE47DD58: /* Christmas Cookies (Granny Raymond's Holiday Cookies) (Christmas2000.far) */

    // Downloads/Christmas2001/Christmas2001.far
    case 0x6C86123E: /* Christmas 2001 - Mistletoe (Mistletoe Ceiling Ornament) (Christmas2001.far) */

    // Downloads/ColumnFrench/ColumnFrench.far
    case 0xE89FF41C: /* Column - French (Pilier Juste ) (ColumnFrench.far) */

    // Downloads/CopedFlowers/CopedFlowers.far
    case 0x5D767E1F: /* Flowers - Outdoor - Coped - White (Albino Poppies) (CopedFlowers.far) */
    case 0x5D723615: /* Flowers - Outdoor - Coped - Orange (Sunburst Poppies) (CopedFlowers.far) */
    case 0x5D7B6688: /* Flowers - Outdoor - Coped - Violets (Tears of the Clown Violets) (CopedFlowers.far) */

    // Downloads/DanceBin/DanceBin.far
    case 0xE998C42D: /* Dance Bin (DanceBin.far) */

    // Downloads/DanceLamp/DanceLamp.far
    case 0xFC76CD86: /* Dance Lamp (DanceLamp.far) */

    // Downloads/dart_board/dart_board.far
    case 0x72A5CBE3: /* Dartboard (Triple Bull Dartboard) (dart_board.far) */

    // Downloads/DormBookcase/DormBookcase.far
    case 0x5EDE78C4: /* Bookshelf - Dorm (Precarious Designs D.I.Y. Bookshelf (DormBookcase.far) */

    // Downloads/DormChairLiving/DormChairLiving.far
    case 0x3EED16B1: /* Chair - Living Room - Dorm (Comfortably Distressed Easy Chair) (DormChairLiving.far) */

    // Downloads/DormLampDesk/DormLampDesk.far
    case 0x0A547057: /* Lamp - Table - Dorm (The Gloominator Desk Lamp) (DormLampDesk.far) */

    // Downloads/DormPainting/DormPainting.far
    case 0xB85049F6: /* Painting - Dorm (The Sims University Pennant) (DormPainting.far) */

    // Downloads/DormSculpture/DormSculpture.far
    case 0x376318CD: /* Sculptures - Dorm (Refreshing Beverage Sculpture by Recycler) (DormSculpture.far) */

    // Downloads/DormStereo/DormStereo.far
    case 0xD5E91904: /* Stereo - Dorm (Senor TinnitisBox oBoom) (DormStereo.far) */

    // Downloads/FenceParty/FenceParty.far
    case 0xA022C70C: /* Fence - Party Lights (Nouveau Nites Party Lights) (FenceParty.far) */

    // Downloads/FlowersRoses/FlowersRoses.far
    case 0xAD591AAC: /* Flowers - Vase - Roses (Queen Vivanco Roses) (FlowersRoses.far) */

    // Downloads/Fountain2x2Deluxe2/Fountain2x2Deluxe2.far
    case 0x785581B5: /* Fountain - Japanese Dragon (Draco and Tohrt) (Fountain2x2Deluxe2.far) */

    // Downloads/Fountain3x3Deluxe2/Fountain3x3Deluxe2.far
    case 0x9B9818C3: /* Fountain - African ("Joe Elephant" Fountain) (Fountain3x3Deluxe2.far) */

    // Downloads/FunHouseTrack4x1/FunHouseTrack4x1.far
    case 0x2DFA28F7: /* Fun House - Track - 4x1 (Extra Straight and Narrow Track) (FunHouseTrack4x1.far) */

    // Downloads/FunHouseTrackLoop/FunHouseTrackLoop.far
    case 0x100A28EF: /* Fun House - Track - Loop (The 3rd Law of Track Riding) (FunHouseTrackLoop.far) */

    // Downloads/GuineaPg/GuineaPg.far
    case 0xC96B93EB: /* Guinea Pig - Cage (Guinea Pig) (GuineaPg.far) */

    // Downloads/HPPottyPack/HPPottyPack.far
    case 0xEAC3D84F: /* Toilet - Portable (ResiStall Parti-Potti) (HPPottyPack.far) */
    case 0xD1BC4074: /* Toilet - Stall (ResiStall Toilet Stall) (HPPottyPack.far) */
    case 0xB7CD406C: /* Toilet - Urinal (Creative Ceramics Art Urinal) (HPPottyPack.far) */

    // Downloads/HungryHamster/HungryHamster.far
    case 0x94CBE49E: /* Game - Hungry Hamster (Hungry Hungry Hamsters!) (HungryHamster.far) */

    // Downloads/JackOLantern/JackOLantern.far
    case 0xF9CA6B20: /* Jack-O-Lantern (Jack-O'-lantern) (JackOLantern.far) */

    // Downloads/Jukebox/Jukebox.far
    case 0x29CB5A51: /* Stereo - Jukebox (Wurl 'N' Hurl Retro Jukebox) (Jukebox.far) */

    // Downloads/LabBin/LabBin.far
    case 0x626ED945: /* Lab Bin (LabBin.far) */

    // Downloads/LampAOLCandle/LampAOLCandle.far
    case 0xEE3F527D: /* Lamp - Table - Candle AOL (Amber Ashes Outdoor Candle) (LampAOLCandle.far) */

    // Downloads/LampGardenUnleashed/LampGardenUnleashed.far
    case 0xDA84FE90: /* Lamp - Garden - Unleashed (Civic Stump) (LampGardenUnleashed.far) */

    // Downloads/LampHulaUke/LampHulaUke.far
    case 0xE53FA2DF: /* Lamp - Hula (table) - Ukelele (Electric `Ukulele Lady Lamp) (LampHulaUke.far) */

    // Downloads/LampsCeilingDeluxe2/LampsCeilingDeluxe2.far
    case 0x9679157C: /* Lamp - Ceiling - Japanese Hanging Paper Lantern ("Shoji Modernos" Ceiling Lamp) (LampsCeilingDeluxe2.far) */

    // Downloads/LampsWallDeluxe2/LampsWallDeluxe2.far
    case 0x1D5672B7: /* Lamp - Wall - African ("OxyDated" Grill Lamp) (LampsWallDeluxe2.far) */

    // Downloads/LampWallAOL/LampWallAOL.far
    case 0x39262C4C: /* Lamp - Wall - AOL (Turkish Turmoil Wall Sconce) (LampWallAOL.far) */

    // Downloads/LampWallAOLSconce/LampWallAOLSconce.far
    case 0x4F8E1C8B: /* Lamp - Wall - Sconce - AOL (Smoky Topaz Wall Sconce) (LampWallAOLSconce.far) */

    // Downloads/LampWallBar/LampWallBar.far
    case 0x108262BE: /* Lamp - Wall - Bar (Neon Flamingo Sign) (LampWallBar.far) */

    // Downloads/Moose/Moose.far
    case 0x62B6F3C1: /* Moose Head (Beaver Pelt Moosehead) (Moose.far) */

    // Downloads/NoPetSign/NoPetSign.far
    case 0xBBA46C20: /* Download - No Pets Sign ("Stray-Away" Pet Prevention System) (NoPetSign.far) */

    // Downloads/Painting1AOL/Painting1AOL.far
    case 0x2FC581AD: /* Painting - Pastel Beach (Effacing Edifice) (Painting1AOL.far) */

    // Downloads/Painting2AOL/Painting2AOL.far
    case 0x2F92CD8F: /* Painting - Seascape Shadowbox (Sandy Shoreline Shadowbox) (Painting2AOL.far) */

    // Downloads/PaintingsDeluxe2/PaintingsDeluxe2.far
    case 0x06FE9FA5: /* Painting - African Mask (Simbabwean Mask) (PaintingsDeluxe2.far) */
    case 0x0298C57C: /* Painting - African Cloth (Floating Mudcloth) (PaintingsDeluxe2.far) */
    case 0x49BD3F98: /* Painting - Japanese Fan (Japanese Wall Fan) (PaintingsDeluxe2.far) */
    case 0x6F885B9F: /* Painting - Japanese Silk (Tree and Mountain As One) (PaintingsDeluxe2.far) */

    // Downloads/PartyBalloons/PartyBalloons.far
    case 0xD1EF8174: /* Balloons - Party (What a Gas! Party Balloons) (PartyBalloons.far) */

    // Downloads/PicnicUmbrellas/PicnicUmbrellas.far
    case 0xE43A2411: /* Picnic Basket - Umbrella - Template (Vacation Island Beach Blanket) (PicnicUmbrellas.far) */
    case 0x353A24BF: /* Picnic Basket - Umbrella - Template (Beach Blanket) (PicnicUmbrellas.far) */
    case 0xB03A243C: /* Picnic Basket - Umbrella - Template (Vacation Island Beach Blanket) (PicnicUmbrellas.far) */

    // Downloads/PlantCarnivore/PlantCarnivore.far
    case 0xBC661500: /* Plant - Table - Carnivore (Cytherea Asilus Casses) (PlantCarnivore.far) */

    // Downloads/Plants2/Plants2.far
    case 0x15316867: /* Plant - Floor - Palm Tree (Potted Palm) (Plants2.far) */
    case 0x15460FCA: /* Shrub - Sword Fern (Sword Fern) (Plants2.far) */
    case 0x154522AF: /* Shrub - Juniper Bush (Juniper Bush) (Plants2.far) */
    case 0x15445522: /* Plant - Floor - Bird of Paradise (Bird of Paradise) (Plants2.far) */

    // Downloads/PottyLamp/PottyLamp.far
    case 0x627F6D5F: /* Potty Lamp (PottyLamp.far) */

    // Downloads/ReclinerAOL/ReclinerAOL.far
    case 0x2BE7CBBA: /* Recliner - Wicker (Sammy's best recliner) (ReclinerAOL.far) */

    // Downloads/RestaurantTill/RestaurantTill.far
    case 0x6A19F431: /* Restaurant Till - 1 (Restaurant Till) (RestaurantTill.far) */
    case 0x6A19F432: /* Restaurant Till - 2 (Restaurant Till - Antique) (RestaurantTill.far) */

    // Downloads/SCDrinks/SCDrinks.far
    case 0xC347D4A8: /* Vending Machine - SimCity Drinks (Disaster Fizz Automated Vendor) (SCDrinks.far) */

    // Downloads/SculpturesDeluxe2/SculpturesDeluxe2.far
    case 0x2BA4426E: /* Sculptures - African Vase (Quasi-African Vase) (SculpturesDeluxe2.far) */
    case 0x6C1821DE: /* Sculptures - African Basket (African Weaved Basket) (SculpturesDeluxe2.far) */
    case 0xAD0DE8FE: /* Sculptures - Japanese Samuari Armor (Samurai Armor Replica by SirPlus!) (SculpturesDeluxe2.far) */
    case 0xE05500F1: /* Sculptures - African Screen (Elephantine Porta-Wall) (SculpturesDeluxe2.far) */
    case 0x934300F1: /* Sculptures - Japanese Screen (Shoji Screen) (SculpturesDeluxe2.far) */
    case 0xFEB80DC3: /* Sculptures - Lawn - African ("Ngatu m'Booe" Figure) (SculpturesDeluxe2.far) */
    case 0x733149C2: /* Sculptures - Lawn - Japanese Pagoda (Plastic Lawn Pagoda) (SculpturesDeluxe2.far) */
    case 0xE5933F98: /* Sculptures - Japanese Bonsai (Bonsai Tree) (SculpturesDeluxe2.far) */

    // Downloads/ShrimpCartReal/ShrimpCartReal.far
    case 0xFEA08F34: /* Food Counter - Cajun (Hellfire Hot Shrimp on a Stick) (ShrimpCartReal.far) */

    // Downloads/SlotMach/SlotMach.far
    case 0x91ED6984: /* Slot Machine (Viva PGT Home Casino) (SlotMach.far) */

    // Downloads/SofaLoveSeatAOL/SofaLoveSeatAOL.far
    case 0xD4588282: /* Sofa - Loveseat - Pressed Metal (Steeling Beauty Loveseat) (SofaLoveSeatAOL.far) */

    // Downloads/SofasAOL/SofasAOL.far
    case 0x3C71D2E9: /* Sofa - Wicker AOL (Sammy's Stretch-out Sofa) (SofasAOL.far) */

    // Downloads/StairSweeping/StairSweeping.far
    case 0x37186734: /* Stair - Sweeping (12 Steps in Stone) (StairSweeping.far) */

    // Downloads/TableDining2AOL/TableDining2AOL.far
    case 0xCDA8D70A: /* Dining Table - Pressed Metal (Steeling Beauty Deck Table) (TableDining2AOL.far) */

    // Downloads/TableDiningAOL/TableDiningAOL.far
    case 0xAB101956: /* Dining Table - Wicker (The Tabletop Treasure) (TableDiningAOL.far) */

    // Downloads/TableEndMMDownload/TableEndMMDownload.far
    case 0x2B357EBA: /* Table - End - MM Download (Crimson Collection Nightstand) (TableEndMMDownload.far) */

    // Downloads/TablesCoffeeDeluxe2/TablesCoffeeDeluxe2.far
    case 0x998EEB44: /* Coffee Table - AfricanTrunk (Trans-continental Travels Trunk) (TablesCoffeeDeluxe2.far) */
    case 0xB11B0D00: /* Coffee Table - Japanese ("Shoji Latte" Table) (TablesCoffeeDeluxe2.far) */

    // Downloads/TablesEndDeluxe2/TablesEndDeluxe2.far
    case 0xA562E989: /* Table - End - Japanese ("Shoji Geo" End Table) (TablesEndDeluxe2.far) */
    case 0xA2F0F11E: /* Table - End - African (Expedition Travel Trunks) (TablesEndDeluxe2.far) */

    // Downloads/TableSoccer/TableSoccer.far
    case 0xF2CB1155: /* Table Soccer (Soccer of the Hand and Mind) (TableSoccer.far) */

    // Downloads/Topiaries/Topiaries.far
    case 0xE4FB60EB: /* Topiaries - Dolphin (The Poetic Porpoise Topiary) (Topiaries.far) */
    case 0xE48328E1: /* Topiaries - Egg (Decorative Egg Topiary) (Topiaries.far) */
    case 0xE482787C: /* Topiaries - Skyscraper (Skyline Topiary) (Topiaries.far) */
    case 0xE48D0746: /* Topiaries - Pyramid (Missink Point Mystery Topiary) (Topiaries.far) */
    case 0xE48C2A23: /* Topiaries - Llama (Surplus Llama Lawn Ornament) (Topiaries.far) */

    // Downloads/TrashPack/TrashPack.far
    case 0xD389C839: /* Trash Can Inside (Professional Trash Can) (TrashPack.far) */
    case 0xC606154B: /* Trash Can Inside clone (Elephant Foot Trash Can) (TrashPack.far) */

    // Downloads/Turkey/Turkey.far
    case 0x515E8635: /* Food - Turkey (SimFarm Turkey Dinner) (Turkey.far) */

    // Downloads/WallLite/WallLite.far
    case 0x7FDF0FC1: /* Lamp - Wall - Brass (Top Brass Sconce) (WallLite.far) */
    case 0x7FD422A4: /* Lamp - Wall - Oval Glass (Oval Glass Sconce) (WallLite.far) */
    case 0x7FBE5529: /* Lamp - Wall - White Globe (White Globe Sconce) (WallLite.far) */
    case 0x7FAB4493: /* Lamp - Wall - Blue Dish (Blue Plate Special Sconce) (WallLite.far) */
        return true;
    default:
        return false;
    }
}

// the category the badge shows: the object's source folder, but a Maxis download from Downloads (2) counts as base game
static int SourceTagCategory(ObjSelector *pSelector)
{
    std::unordered_map<const ObjSelector *, int>::const_iterator it = s_SourceOf.find(pSelector);
    if (it == s_SourceOf.end())
        return -1;
    if (it->second == 2 && IsMaxisDownloadGuid(SelectorGuid(pSelector)))
        return 0;
    return it->second;
}

// ---- the badges --------------------------------------------------------------------------------------------------------
static const char *const s_apszTag[13] = { "dl", "us", "ll", "hp", "hd", "va", "dx", "ul", "ss", "ex", "nd", "mm", "se" };
static int TagSlot(int nCategory)
{
    switch (nCategory)
    {
    case 2:    return 0;    // Downloads
    case 3:    return 1;    // UserObjects
    case 4:    return 2;    // Livin' Large
    case 8:    return 3;    // House Party
    case 16:   return 4;    // Hot Date
    case 32:   return 5;    // Vacation
    case 64:   return 6;    // Deluxe
    case 128:  return 7;    // Unleashed
    case 256:  return 8;    // Superstar
    case 512:  return 9;    // ExpansionShared
    case 1024: return 10;   // NPC date
    case 2048: return 11;   // Makin' Magic
    case 4096: return 12;   // Seasons (ExpansionPack8)
    default:   return -1;   // base game, people, unknown: no badge
    }
}

// mods\catalog_badges.bmp: all 13 badges side by side, slot n at cell n (s_apszTag's order), read once at the first badge.
// Exactly the file the mod ships: 169 x 13, 24-bit, uncompressed, bottom-up rows (each 507 bytes + 1 of padding).
// Anything else means no badges (logged once).
enum { kCell = 13, kStripW = 13 * kCell, kStripH = kCell, kStripPitch = (kStripW * 3 + 3) & ~3, kStripOff = 54 };
static bool s_bStripTried, s_bStripOk;
static unsigned int s_Strip[kStripW * kStripH];     // BGRA, top row first

static bool LoadStrip()
{
    if (s_bStripTried)
        return s_bStripOk;
    s_bStripTried = true;
    char szPath[MAX_PATH];
    _snprintf_s(szPath, sizeof szPath, _TRUNCATE, "%s\\mods\\catalog_badges.bmp", s_api->exeDir);
    static unsigned char d[kStripOff + kStripPitch * kStripH];
    DWORD nRead = 0;
    HANDLE hFile = CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    bool bRead = hFile != INVALID_HANDLE_VALUE && GetFileSize(hFile, 0) == sizeof d && ReadFile(hFile, d, sizeof d, &nRead, 0) &&
                 nRead == sizeof d;
    if (hFile != INVALID_HANDLE_VALUE)
        CloseHandle(hFile);
    if (!bRead || d[0] != 'B' || d[1] != 'M' || *(unsigned *)&d[10] != kStripOff || *(int *)&d[18] != kStripW ||
        *(int *)&d[22] != kStripH || *(unsigned short *)&d[28] != 24 || *(unsigned *)&d[30] != 0)
    {
        s_api->Log("[catalog_badges] %s: missing, or not the %dx%d 24-bit badge strip the mod ships: no badges", szPath, kStripW,
                   kStripH);
        return false;
    }
    for (int y = 0; y < kStripH; y++)
    {
        const unsigned char *pRow = d + kStripOff + kStripPitch * (kStripH - 1 - y);
        for (int x = 0; x < kStripW; x++)
            s_Strip[y * kStripW + x] = pRow[3 * x] | (pRow[3 * x + 1] << 8) | (pRow[3 * x + 2] << 16) | 0xFF000000u;
    }
    s_bStripOk = true;
    return true;
}

#if GAME_CC
// 2003: the badge's cell is copied into the button's 16-bit buffer, in its own 555 / 565 format, after the button drew
// itself
static void DrawTag(void *pBtn, int nCategory)
{
    int nSlot = TagSlot(nCategory);
    if (nSlot < 0 || !LoadStrip())
        return;
    const int nW = kCell, nH = kCell;
    cTSBuffer *pBuf = WinBuffer(pBtn);
    if (!pBuf || !BufLock(pBuf))
        return;
    unsigned short *pBits = BufBits(pBuf);
    int nPitch = BufPitch(pBuf) / 2;
    bool b565 = BufIs565(pBuf);
    const cTSRect &rc = WinDrawRect(pBtn), &rcBuf = BufBounds(pBuf);
    long nLeft = rc.right - 2 - nW, nTop = rc.bottom - 2 - nH;
    for (int y = 0; pBits && y < nH; y++)
        for (int x = 0; x < nW; x++)
        {
            long bx = nLeft + x, by = nTop + y;
            if (bx < rcBuf.left || by < rcBuf.top || bx >= rcBuf.right || by >= rcBuf.bottom)
                continue;
            unsigned int c = s_Strip[y * kStripW + nSlot * kCell + x];
            int r = (c >> 16) & 0xFF, g = (c >> 8) & 0xFF, b = c & 0xFF;
            pBits[by * nPitch + bx] = b565 ? (unsigned short)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
                                           : (unsigned short)(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
        }
    BufUnlock(pBuf);
}
#else
// Legacy: the strip becomes one texture (the game's own loader), uploaded once at the first badge: each texture upload
// stalls a frame, most of all on a software Vulkan driver, and every badge then uses the same texture, so their quads do
// not split the frame's batches
static ImageRes *s_pAtlas;              // held for the game's lifetime (its one reference is never released)
static bool s_bAtlasTried;

static ImageRes *TagAtlas()
{
    if (s_bAtlasTried)
        return s_pAtlas;
    s_bAtlasTried = true;
    if (!LoadStrip())
        return 0;
    ImageDataSrc src = {};
    src.m_nKind = 1;
    src.m_nWidth = kStripW;
    src.m_nHeight = kStripH;
    src.m_nRowPitch = kStripW * 4;
    src.m_nFormat = 44;                                 // VK_FORMAT_B8G8R8A8_UNORM
    src.m_fnDecode = [](const ImageDataSrc &, std::byte *pDst, const TexLoadOptions &)
    {
        memcpy(pDst, s_Strip, sizeof s_Strip);
    };
    TexLoadOptions opts;
    opts.m_nSamplerIndex = 0;                           // nearest: drawn 1:1
    void *pDevice = Call<void *>(A::Graphics_GetCurrentTarget);
    if (pDevice)
        Call<void *>(A::Texture_LoadWithDecoder, &s_pAtlas, pDevice, &src, &opts);   // RefHandle<ImageRes>: one pointer
    return s_pAtlas;
}

static void DrawTag(void *pBtn, int nCategory)
{
    int nSlot = TagSlot(nCategory);
    if (nSlot < 0)
        return;
    ImageRes *pAtlas = TagAtlas();
    if (!pAtlas || !pAtlas->m_Tex.m_hSet)
        return;
    void *pDevice = Call<void *>(A::Graphics_GetCurrentTarget);
    if (!pDevice)
        return;
    void *pCanvas = ThisCall<void *>(A::RenderDevice__GetCurrentState, pDevice);   // Canvas: a RenderPassState *
    const cTSRect &rc = WinDrawRect(pBtn);
    const float fW = (float)kCell, fH = (float)kCell;
    Float2 tl = { (float)rc.right - 2.0f - fW, (float)rc.bottom - 2.0f - fH };
    Float2 br = { tl.x + fW, tl.y + fH };
    Float2 uvTL = { (float)nSlot / 13.0f, 0.0f };
    Float2 uvBR = { (float)(nSlot + 1) / 13.0f, 1.0f };
    unsigned __int64 hSet = pAtlas->m_Tex.m_hSet;
    ThisCall<void>(A::Canvas__DrawTexturedQuad_2, &pCanvas, &hSet, &tl, &br, 0.0f, &uvTL, &uvBR, 0xFFFFFFFFu, (const void *)0);
}
#endif

typedef bool(__thiscall *PFN_ForegroundBlt)(void *pBtn);
static PFN_ForegroundBlt o_ForegroundBlt;
static bool __fastcall W_ForegroundBlt(void *pBtn, void *)
{
    bool r = o_ForegroundBlt(pBtn);
    if (s_nBadges != kBadgesOff)
    {
        void *pProduct = ButtonProduct(pBtn);
        if (pProduct && ProductKind(pProduct) == 1 && ProductSelector(pProduct))
        {
            int nCategory = SourceTagCategory(ProductSelector(pProduct));
            if (s_nBadges == kBadgesAll || nCategory == 2)
                DrawTag(pBtn, nCategory);
        }
    }
    return r;
}

// ---- install -----------------------------------------------------------------------------------------------------------
struct Hook { const char *pszName; unsigned va; void *pFn; void **ppOrig; };
#define WRAP(site, fn, orig) { #site, A::site, (void *)&fn, (void **)&orig }
static const Hook s_Hooks[] = {
    WRAP(ObjectFolder__AddAllSelectors,             W_AddAllSelectors, o_AddAllSelectors),
    WRAP(ProductButton__ForegroundBlt,              W_ForegroundBlt, o_ForegroundBlt),
};
static const int kHookCount = (int)(sizeof s_Hooks / sizeof s_Hooks[0]);

static const GenSig *FindSig(unsigned va)
{
    for (const GenSig &s : g_GenSigs)
        if (s.va == va)
            return &s;
    return 0;
}

extern "C" __declspec(dllexport) int __cdecl SimsMod_Init(const SimsLoaderApi *api)
{
    if (api->version != SIMSMOD_API_VERSION)
        return 1;
    s_api = api;
    g_exeBase = api->exeBase;
    // every site must match its signature, or nothing is patched
    for (const Hook &h : s_Hooks)
    {
        const GenSig *pSig = FindSig(h.va);
        char why[160] = "no signature";
        if (!pSig || !api->SigCheck(&pSig->sig, why, sizeof why))
        {
            api->Log("[catalog_badges] %s @ 0x%06x: SIGNATURE MISMATCH (%s): nothing patched", h.pszName, h.va, why);
            return 2;
        }
    }
    int nOk = 0;
    for (const Hook &h : s_Hooks)
        if (api->Detour(h.pszName, &FindSig(h.va)->sig, h.pFn, h.ppOrig) && *h.ppOrig)
            ++nOk;
    if (nOk != kHookCount)
    {
        api->Log("[catalog_badges] only %d of %d hooks installed", nOk, kHookCount);
        return 3;
    }
    if (SimsMod_HasOptions(api))
    {
        static const SimsModOption kTitle = { "catalog_badges", "title", "Catalog UI", 0, SIMSMOD_OPT_TITLE, 0, 0, 0, 0, 0, 0 };
        static const char *const kChoices[] = { "Off", "All", "DL only" };   // the popup's value column is 64 px
        static const SimsModOption kEnabled = { "catalog_badges", "enabled", "Catalog badges",
            "A small badge on each Buy and Build mode thumbnail. All: the expansion pack the object belongs to, or "
            "DL / US for custom content from Downloads / UserObjects (base game objects have none). DL only: just "
            "the DL badge, on objects from the Downloads folder (Maxis's own downloads count as the base game).",
            SIMSMOD_OPT_CHOICE, kBadgesAll, 0, 2, 1, kChoices, 3 };
        api->RegisterOption(&kTitle, 0, 0);
        s_nBadges = api->RegisterOption(&kEnabled, OnOptionChanged, 0);
    }
    static const char *const kLogNames[] = { "off (mod options)", "all sources", "Downloads only" };
    api->Log("[catalog_badges] %d hooks installed; badges: %s", nOk, s_nBadges >= 0 && s_nBadges <= 2 ? kLogNames[s_nBadges] : "?");
    return 0;
}
