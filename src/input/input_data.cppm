module;
// C++ standard
#include <cstdint>
#include <type_traits>

export module input.data;

export enum PlayerIndex : std::uint8_t {
    e_p1,
    e_p2,
    // e_p3,
    // e_p4,
    e_pn,
};
export enum ControlEncoding : std::uint8_t {
    e_control__up,
    e_control__down,
    e_control__m_up,
    e_control__m_down,
    e_control__left,
    e_control__right,
    e_control__m_left,
    e_control__m_right,
    e_control__t_punch,
    e_control__t_kick,
    e_control__s_punch,
    e_control__s_kick,
    e_control__jump,
    e_control__shield,
    e_control__run,
    e_control__key_n,
};

// The basic input structs (trivially copyable) 
export struct InputAligned {
    std::uint8_t mMovementX{ 0 };
    std::uint8_t mMovementY{ 0 };
    std::uint8_t mAttack{ 0 };
    std::uint8_t mMotionX{ 0 };
    std::uint8_t mMotionY{ 0 };
    bool mJump{ false };
    bool mShield{ false };
    bool mRun{ false };
    bool mDisconnect{ false };
    InputAligned() :
        mMovementX(0),
        mMovementY(0),
        mAttack(0),
        mMotionX(0),
        mMotionY(0),
        mJump(false),
        mShield(false),
        mRun(false),
        mDisconnect(false)
    {}
};
export struct InputCompressed {
    std::uint8_t mMovementX : 2;
    std::uint8_t mMovementY : 2;
    std::uint8_t mAttack : 4;
    //------------------------
    std::uint8_t mMotionX : 2;
    std::uint8_t mMotionY : 2;
    std::uint8_t mJump : 1;
    std::uint8_t mShield : 1;
    std::uint8_t mRun : 1;
    std::uint8_t mDisconnect : 1;
    InputCompressed() :
        mMovementX(0),
        mMovementY(0),
        mAttack(0),
        mMotionX(0),
        mMotionY(0),
        mJump(0),
        mShield(0),
        mRun(0),
        mDisconnect(0)
    {}
    std::uint16_t getWhole()
    {
        return (this->mDisconnect | this->mRun << 1 | this->mShield << 2 | this->mJump << 2 | this->mMotionY << 4 | this->mMotionX << 6 | this->mAttack << 8 | this->mMotionY << 12 | this->mMovementX << 14);
    }
};
export struct InputSave {
    InputCompressed mCompressed[e_pn]{};
};
static_assert(std::is_copy_constructible_v<InputAligned> == true);
static_assert(std::is_trivially_copyable_v<InputAligned> == true);
static_assert(std::is_copy_constructible_v<InputCompressed> == true);
static_assert(std::is_trivially_copyable_v<InputCompressed> == true);
static_assert(std::is_copy_constructible_v<InputSave> == true);
static_assert(std::is_trivially_copyable_v<InputSave> == true);

enum MovementVert : std::uint8_t {
    e_move_vert_neutral,
    e_move_vert_up,
    e_move_vert_down,
};
enum MovementHori : std::uint8_t {
    e_move_hori_neutral,
    e_move_hori_left,
    e_move_hori_right,
};
enum MotionVert : std::uint8_t {
    e_motion_vert_neutral,
    e_motion_vert_up,
    e_motion_vert_down,
};
enum MotionHori : std::uint8_t {
    e_motion_hori_neutral,
    e_motion_hori_left,
    e_motion_hori_right,
};
// direction
#define FACE_LEFT    -1
#define FACE_RIGHT    1
enum Attack : std::uint8_t {
    e_attack_null,
    e_trad_p,
    e_trad_k,
    e_pk_grab,
    e_smash_p,
    e_pp_parry,
    e_pk_turn_animal,
    e_ppk_turn_animal,
    e_smash_k,
    e_pk_turn_human,
    e_kk_hop,
    e_pkk_turn_human,
    e_pk_taunt,
    e_ppk_taunt,
    e_kpk_taunt,
    e_pkpk_taunt,
};
enum Action : std::uint8_t {
    e_action_null,
    e_action_jump,
    e_action_shield,
};
enum Motion : std::uint8_t {
    //level_1
    e___5,
    e___1,
    e___2,
    e___3,
    e___4,
    e___6,
    e___7,
    e___8,
    e___9,

    //level_2
    e__24,
    e__21,
    e__23,
    e__26,

    e__62,
    e__63,
    e__69,
    e__68,

    e__86,
    e__89,
    e__87,
    e__84,

    e__48,
    e__47,
    e__41,
    e__42,

    //level_3
    e_248,
    e_241,
    e_214,
    e_236,
    e_263,
    e_268,

    e_624,
    e_623,
    e_632,
    e_698,
    e_689,
    e_684,

    e_862,
    e_869,
    e_896,
    e_874,
    e_847,
    e_842,

    e_486,
    e_487,
    e_478,
    e_412,
    e_421,
    e_426,

    //level_4
    e_360,
    e_720,
    e_dcf,
    e_dcb,
};

export class InputData
{
public:
    InputData() {}
    ~InputData() {}
    ///*
    const std::uint8_t mMovementVert[4] = 
    { 
        e_move_vert_neutral,            // 00 = 0
        e_move_vert_up,                 // 01 = 1
        e_move_vert_down,               // 10 = 2
        e_move_vert_up,                 // 11 = 3
    };
    const std::uint8_t mMovementHori[4] = 
    { 
        e_move_hori_neutral,            // 00 = 0
        e_move_hori_left,               // 01 = 1
        e_move_hori_right,              // 10 = 2
        e_move_hori_neutral,            // 11 = 3
    };
    const std::uint8_t mMotionVert[16] =
    {
        e_motion_vert_neutral,          // 0000 = 0 
        e_motion_vert_up,               // 0001 = 1
        e_motion_vert_down,             // 0010 = 2
        e_motion_vert_up,               // 0011 = 3
        e_motion_vert_up,               // 0100 = 4
        e_motion_vert_up,               // 0101 = 5
        e_motion_vert_up,               // 0110 = 6
        e_motion_vert_up,               // 0111 = 7
        e_motion_vert_down,             // 1000 = 8
        e_motion_vert_down,             // 1001 = 9
        e_motion_vert_down,             // 1010 = 10
        e_motion_vert_down,             // 1011 = 11
        e_motion_vert_up,               // 1100 = 12
        e_motion_vert_up,               // 1101 = 13
        e_motion_vert_up,               // 1110 = 14
        e_motion_vert_up,               // 1111 = 15

    };
    const std::uint8_t mMotionHori[16] =
    {
        e_motion_hori_neutral,          // 0000 = 0
        e_motion_hori_left,             // 0001 = 1
        e_motion_hori_right,            // 0010 = 2
        e_motion_hori_neutral,          // 0011 = 3
        e_motion_hori_left,             // 0100 = 4
        e_motion_hori_left,             // 0101 = 5
        e_motion_hori_left,             // 0110 = 6
        e_motion_hori_left,             // 0111 = 7
        e_motion_hori_right,            // 1000 = 8
        e_motion_hori_right,            // 1001 = 9
        e_motion_hori_right,            // 1010 = 10
        e_motion_hori_right,            // 1011 = 11
        e_motion_hori_neutral,          // 1100 = 12
        e_motion_hori_neutral,          // 1101 = 13
        e_motion_hori_neutral,          // 1110 = 14
        e_motion_hori_neutral,          // 1111 = 15

    };

//    const std::uint8_t AttackAction[16] =
//    {
//        no_attack,                // 0000 = 0
//        trad_p,                    // 0001 = 1
//        trad_k,                    // 0010 = 2
//        pk_grab,                // 0011 = 3
//        smash_P,                // 0100 = 4
//        pP_parry,                // 0101 = 5
//        Pk_turn_animal,            // 0110 = 6
//        pPk_turn_animal,        // 0111 = 7
//        smash_K,                // 1000 = 8
//        pK_turn_human,            // 1001 = 9
//        kK_hop,                    // 1010 = 10
//        pkK_turn_human,            // 1011 = 11
//        PK_taunt,                // 1100 = 12
//        pPK_taunt,                // 1101 = 13
//        kPK_taunt,                // 1110 = 14
//        pkPK_taunt,                // 1111 = 15
//    };
//    const std::uint8_t NormalAction[4] =
//    {
//        no_action,                // 000 = 0
//        action_jump,            // 001 = 1
//        action_shield,            // 010 = 2
//        action_jump,            // 011 = 3
//    };
};

class MotionData
{
public:
    const std::uint8_t mMotionBoth[2][3][3] =
        // [direction] [motionX] [motionY]
    {
        // dir left
        {// [neutr][top  ][down ]
            {e___5, e___8, e___2},    // neutral
            {e___6, e___9, e___3},    // left
            {e___4, e___7, e___1},    // right
        },
        // dir right
        {
            {e___5, e___8, e___2},    // neutral
            {e___4, e___7, e___1},    // left
            {e___6, e___9, e___3},    // right
        },
    };
    ///*
    const std::uint8_t mMotionSeq[e_426 + 1][e___9 + 1] =
        // [past][current]
    {
    //    [e___5, e___1, e___2, e___3, e___4, e___6, e___7, e___8, e___9]
        //level 0
        {e___5, e___1, e___2, e___3, e___4, e___6, e___7, e___8, e___9},    //    e___5

        //level 1
        {e___5, e___1, e__42, e___3, e__24, e___6, e___7, e___8, e___9},    //    e___1
        {e___5, e__21, e___2, e__23, e__24, e__26, e___7, e___8, e___9},    //    e___2
        {e___5, e___1, e__62, e___3, e___4, e__26, e___7, e___8, e___9},    //    e___3
        {e___5, e__41, e__42, e___3, e___4, e___6, e__47, e__48, e___9},    //    e___4
        {e___5, e___1, e__62, e__63, e___4, e___6, e___7, e__68, e__69},    //    e___6
        {e___5, e___1, e___2, e___3, e__84, e___6, e___7, e__48, e___9},    //    e___7
        {e___5, e___1, e___2, e___3, e__84, e__86, e__87, e___8, e__89},    //    e___8
        {e___5, e___1, e___2, e___3, e___4, e__86, e___7, e__68, e___9},    //    e___9

        //level 2
        {e__24, e_241, e__42, e___3, e__24, e___6, e_248, e_248, e___9},    //    e__24
        {e__21, e__21, e__42, e___3, e_214, e___6, e_248, e_248, e___9},    //    e__21
        {e__23, e___1, e__62, e__23, e___4, e_236, e___7, e_268, e_268},    //    e__23
        {e__26, e___1, e__62, e_263, e___4, e__26, e___7, e_268, e_268},    //    e__26

        {e__62, e_624, e__62, e_623, e_624, e__26, e___7, e___8, e___9},    //    e__62
        {e__63, e_624, e_632, e__63, e_624, e__26, e___7, e___8, e___9},    //    e__63
        {e__69, e___1, e___2, e___3, e_684, e__86, e_684, e_698, e__69},    //    e__69
        {e__68, e___1, e___2, e___3, e_684, e__86, e_684, e__68, e_689},    //    e__68

        {e__86, e___1, e_862, e_862, e___4, e__86, e___7, e__68, e_869},    //    e__86
        {e__89, e___1, e_862, e_862, e___4, e_896, e___7, e__68, e__89},    //    e__89
        {e__87, e_842, e_842, e___3, e_874, e___6, e__87, e__48, e___9},    //    e__87
        {e__84, e_842, e_842, e___3, e__84, e___6, e_847, e__48, e___9},    //    e__84

        {e__48, e___1, e___2, e___3, e__84, e_486, e_487, e__48, e_486},    //    e__48
        {e__47, e___1, e___2, e___3, e__84, e_486, e__47, e_478, e_486},    //    e__47
        {e__41, e__41, e_412, e_426, e__24, e_426, e___7, e___8, e___9},    //    e__41
        {e__42, e_421, e__42, e_426, e__24, e_426, e___7, e___8, e___9},    //    e__42

        //level 3
        {e_248, e_248, e_248, e_360, e_248, e_360, e_248, e_248, e_360},    //    e_248
        {e_241, e_241, e_412, e_426, e_241, e_426, e___7, e___8, e___9},    //    e_241
        {e_214, e__41, e__42, e___3, e_214, e___6, e_248, e_248, e___9},    //    e_214
        {e_236, e___1, e__62, e__63, e___4, e_236, e___7, e_268, e_268},    //    e_236
        {e_263, e_624, e_632, e_263, e_624, e_263, e___7, e___8, e___9},    //    e_263
        {e_268, e_360, e_268, e_268, e_360, e_268, e_360, e_268, e_268},    //    e_268

        {e_624, e_624, e_624, e_624, e_624, e_624, e_360, e_360, e_360},    //    e_624
        {e_623, e___1, e_623, e_623, e___4, e_236, e___7, e_268, e_268},    //    e_623
        {e_632, e_624, e_632, e__23, e_624, e__26, e___7, e___8, e___9},    //    e_632
        {e_698, e___1, e___2, e___3, e_684, e__86, e_684, e_698, e__89},    //    e_698
        {e_689, e___1, e_862, e_862, e___4, e_896, e___7, e_689, e_689},    //    e_689
        {e_684, e_360, e_360, e_360, e_684, e_684, e_684, e_684, e_684},    //    e_684

        {e_862, e_360, e_862, e_862, e_360, e_862, e_360, e_862, e_862},    //    e_862
        {e_869, e___1, e___2, e___3, e_684, e_869, e_684, e_698, e_869},    //    e_869
        {e_896, e___1, e_862, e_862, e___4, e_896, e___7, e__68, e__69},    //    e_896
        {e_874, e_842, e_842, e___3, e_874, e___6, e__47, e__48, e___9},    //    e_874
        {e_847, e___1, e___2, e___3, e_847, e_486, e_847, e_478, e_486},    //    e_847
        {e_842, e_842, e_842, e_360, e_842, e_360, e_842, e_842, e_360},    //    e_842

        {e_486, e_360, e_360, e_360, e_486, e_486, e_486, e_486, e_486},    //    e_486
        {e_487, e_842, e_842, e___3, e_874, e___6, e_487, e_487, e___9},    //    e_487
        {e_478, e___1, e___2, e___3, e__84, e_486, e__87, e_478, e_486},    //    e_478
        {e_412, e__21, e_412, e_426, e__24, e_426, e___7, e___8, e___9},    //    e_412
        {e_421, e_421, e_421, e___3, e_214, e___6, e_248, e_248, e___9},    //    e_421
        {e_426, e_426, e_426, e_426, e_426, e_426, e_360, e_360, e_360},    //    e_426
    };
    //*/

};