//========================================================================================
// 僵尸无视距离全图索敌（Patch: RangeJA + PathLengthJA + DHook: CHostage_Idle）
//========================================================================================

void PatchRangeJA()
{
    Handle gc = LoadGameConfigFile(GAMEDATA_CUSTOM);
    if (gc == INVALID_HANDLE)
        SetFailState("[hzs_zombieskill] Failed to load gamedata");

    Address jaAddr = GameConfGetAddress(gc, "RangeJAAddr");
    if (jaAddr == Address_Null)
        SetFailState("[hzs_zombieskill] Failed to resolve RangeJA address");

    // 0F 87 xx xx xx xx → 6x NOP（跳过 distance>2000 的 giveUp return）
    for (int i = 0; i < 6; i++)
        StoreToAddress(jaAddr + view_as<Address>(i), 0x90, NumberType_Int8);

    LogMessage("[hzs_zombieskill] Patched RangeJA at %X", jaAddr);

    delete gc;
}

void PatchPathLengthJA()
{
    Handle gc = LoadGameConfigFile(GAMEDATA_CUSTOM);
    if (gc == INVALID_HANDLE)
        SetFailState("[hzs_zombieskill] Failed to load gamedata");

    Address jaAddr = GameConfGetAddress(gc, "PathLengthJAAddr");
    if (jaAddr == Address_Null)
        SetFailState("[hzs_zombieskill] Failed to resolve PathLength address");

    // 0F 87 xx xx xx xx → 6x NOP（跳过路径长度 > 4000 的 giveUp return）
    for (int i = 0; i < 6; i++)
        StoreToAddress(jaAddr + view_as<Address>(i), 0x90, NumberType_Int8);

    LogMessage("[hzs_zombieskill] Patched PathLengthJA at %X", jaAddr);

    delete gc;
}

void PrepIdleDetour()
{
    Handle gc = LoadGameConfigFile(GAMEDATA_CUSTOM);
    if (gc == INVALID_HANDLE)
        SetFailState("[hzs_zombieskill] Failed to load gamedata");

    g_hIdleDetour = DHookCreateDetour(Address_Null, CallConv_THISCALL, ReturnType_Void, ThisPointer_CBaseEntity);
    DHookSetFromConf(g_hIdleDetour, gc, SDKConf_Signature, "CHostage_Idle");
    DHookAddParam(g_hIdleDetour, HookParamType_Int);   // 1.12 零参数 detour 会在 DHookEnableDetour 崩溃，补占位参数

    if (!DHookEnableDetour(g_hIdleDetour, false, OnIdle_Pre))
        SetFailState("[hzs_zombieskill] Failed to enable CHostage_Idle detour");

    delete gc;
}

public MRESReturn OnIdle_Pre(int zombie, Handle hParams)
{
    return MRES_Supercede;
}

//========================================================================================
// 避免颜色校正实体影响所有人（DHook: CColorCorrection::UpdateTransmitState）
//========================================================================================

void PrepCCDetour()
{
    Handle gc = LoadGameConfigFile(GAMEDATA_CUSTOM);
    if (gc == INVALID_HANDLE)
        SetFailState("[hzs_zombieskill] Failed to load gamedata");

    // CColorCorrection vtable = UpdateTransmitState：32 位 index 19，64 位 21（IDA 实测，64 位 CBaseEntity 多了 2 个虚函数）
    int off = GameConfGetOffset(gc, "CCUpdateTransmitStateIndex");
    if (off == -1)
        SetFailState("[hzs_zombieskill] Failed to read CCUpdateTransmitStateIndex offset");

    g_hShouldTransmitDetour = DHookCreate(off, HookType_Entity, ReturnType_Int, ThisPointer_CBaseEntity);
    if (g_hShouldTransmitDetour == INVALID_HANDLE)
        LogError("[hzs_zombieskill] Failed to create UpdateTransmitState vtable hook");

    delete gc;
}

public MRESReturn OnCCUpdateTransmitState_Pre(int entity, Handle hReturn)
{
    DHookSetReturn(hReturn, 0);
    return MRES_Supercede;
}
