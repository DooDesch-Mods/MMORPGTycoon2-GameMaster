// Length and SHA-256 of the functions of MT2.exe, Steam build 26719430, that this mod calls or replaces.
#pragma once
#include "game.h"

namespace gamemaster::game {
struct Pin {
    uintptr_t rva;
    size_t length;
    const char* sha256;
};
constexpr Pin pins[] = {
    {current_map, 277, "c64215a56c45f31af832823d94e82be13f9c77b286c6d7953f0283130ddc52cf"},
    {can_log_in, 285, "90dc49a8381394b529d63e347e78f0495ad5a7bc71d8ce74b5c93e27b00378da"},
    {start_region, 467, "f3e9adadf8773c30202e7fe0b4a47217f4dcdc29b63cd60d1afa18ad4d8e7bcd"},
    {region_at, 123, "5f3f010882cb4b38f2edf07b3a4d57f879ad5619c89f471901883c4c548b5226"},
    {create_subscriber, 375, "caa54179dade4ee571249c20feabe4d88a8dc8e4efd365db7c8afd3731e01f27"},
    {make_character, 1562, "696b9dfdb44d98cc71dd2fe7c890a6f4b89c826bb573f9cc173f15c3358b7209"},
    {log_in, 89, "ee0c6e2a614f97716d59da38698e7ff2eb02c15aac344c777927793d8a1227f4"},
    {log_out, 930, "05382c357a44b92ff4b8907fabc617286f7b60b039412add370766412079cb41"},
    {take_control, 401, "0a7fe278dd8b104050591d0cca4531461f700e4bf956dd02424294752c52195d"},
    {release_control, 404, "1c25877659be6d72b0fda04f4d6f2707ae8a835a88f8629bce4ff4459e2e6967"},
    {label_shown, 29, "337f6fc26a80f95572fd2cb16717d4629aa8508f5c4daa00c773d4655f5d2aea"},
    {update_label, 1427, "ca891f57564b90cc8e360cc02c6585a5153207e1da11a294889f2e2685bc5e39"},
    {badge_kinds, 461, "3f2f60b614e93e10d42037fa2e6d6613aa5674fce2d74ad00662559dcb80c85d"},
    {make_badge_kind, 274, "280256ef546f23ac5bb18deb2823934820e11525e9a3b1034d7b97e79c571c45"},
    {make_badge, 91, "cd656ca923b16fc17154d5e97af7d68e03df39e0cc52a235e2b142befa3dcf03"},
    {scene_of, 119, "af267998ee1f43970e7f1362eef643ec6d933c5fd02e96c2fe2d006f686b4373"},
    {brain_tick, 1456, "dfee4d96818a1db853e7636007b385f8b082ecf91fa094ba847ce884cfa8fcde"},
    {brain_event, 486, "ceca24ec9bf8ca4474399276755b22a4b280262660cdc8abb9fd496cee3ce6f3"},
    {drop_invalid, 162, "3e5015d36a7c20e86ea9a6e8b9895cc38100689d0cc5d986b80f95ae601211d9"},
    {clear_actions, 215, "716cf98466363a518a7902e39c165debbda1b383a1c3ff93a05c506386658dff"},
    {insert_action, 119, "d8434cd636be0d9fbc2a63c2e55c65c7871efaa5ebd16f8fa2c0cab120178bc3"},
    {new_action, 560, "856560308edf59a808d0293907fb11687e65411fdeeb82bf72aaaf834088c549"},
    {end_action, 279, "4f02bac73263a24addc08f4777081e46cec80f7226d8620eb37260cf2db4a44c"},
    {append_action, 412, "07054a53d2b5445c364c917cdc5c04075f5daf0679bdc15a468a48b883e99c33"},
    {start_action, 178, "415cd477182bb68fe00ddc2268ab767a36c2b08e06c0f5ffcdf13ba1e7927fe1"},
    {allocate, 70, "489c3b648f203b32dd1efbfe0117fc949e64815476247fe7f0ce81410ee8fa22"},
    {release, 5, "e9ab90c444349e5519ccd2b45abfa34798b6965f642cb676d8261ec3a872d6fc"},
    {allocate_array, 70, "cab681b69b2af0e02cb2c8b1a07d6f9d261568c15144a39e3bc416a12d9fc188"},
    {release_array, 5, "24553a6120242bf5304f3fb68e3abb407a2d1a7bc67a7c911f89c93d36b447bf"},
    {make_link, 228, "bb89f224bc7379b7d5e6f7f0ada2a9299538b424103e426a6d7a9649f4559615"},
    {set_link, 167, "a6442a241b0ecc80b48785460eabd175ba462fd6dfc5f2889c09749ea9816a5a"},
    {get_link, 166, "e905a9889cdf7041ac70cdebbcd9281e9b1ed7625ec63cfd39b1532d4f460871"},
    {set_giver, 110, "21200245664937535113821b49b91cf574887cb54f79fec326a653a73cb7ac38"},
    {characters_near, 1338, "4321a23de793ad9c439b0f29ffc885abcf05d5a1c393d37e11e3794de34eb089"},
    {target_of, 16, "d66f3071dce061d4d432fd872c1b356b3dc08d2ebdbdd02f1e8d87a7263fcc9e"},
    {set_threat, 677, "9f20717e60a0b9154c688d3639e1fec006ab9175ba7ac91f522c6a2f83a2896c"},
    {is_weak, 91, "f3e7b73f83e08e6cd8c28c5ebcd99e986a8ef117c084e6d9dbfd8ab80fee1677"},
    {stop_moving, 19, "65e92d50d9763fa21e14b43fd778e9d56b036827a1f9d311d717bca1042179df"},
    {leave_party, 600, "f0bf239ebdb04f463c519b99368e0713d1864ba67f099dee7d03cc2355f1f7d4"},
    {revive, 37, "d2b4cdecfd1868b18c3401b5c9ad10b51fb0ec847bb78f5de25164b82f7d7469"},
    {quest_row, 132, "27b968b4b4d3925bb6652b2d35b31e0607f0eb2bf1215e38147c8ac72d51d921"},
    {quest_complete, 395, "89659ce906585867c0267db33583ccb7897d47d27acb1358886f7cb872eac7e4"},
    {make_text, 180, "ba10d3a02d35a530d90c715559a1d9105e0957c9d2bfa08e0dd6896b4f5fa7a1"},
    {drop_arguments, 169, "6f1a11a441f1444800a4d051034d4780bc1877837236124d6e8cf3fc954b91d8"},
    {drop_string, 25, "8721e2502357123267a8e9510ee755adac5f43e9fdefc725c39cee84c09e2a3d"},
    {float_text, 116, "37832a863109d91c7d59fbd0725a0461ec69d57aa58ef8a7cbbf039611262693"},
    {assign_string, 190, "33731b7d3d17dcd2f9b29aa5ce472d51b3b350c58ac499eda14cbd3566d29ce8"},
};
}
