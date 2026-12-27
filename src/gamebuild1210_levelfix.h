#pragma once
// The level fixes' addresses, functions, slots and types (src/levelfix.h's Addr, kCode, kSlots, kNames) as the 2026-12-10 update has them (Steam
// build 27127625, PE stamp 0x6B073CB0, build\bf3_mem_20261210_update.exe): each row the original build's row, mapped with tools\portmap.py's Mapper
// (every one HIGH: every function the same whole code, only the addresses in it moved). tools\levelfixtest.cpp proves them against that image. Kept
// here, not in gamebuild1210.h, because levelfix.h takes its table whole. Included by levelfix.h only.

namespace levelfix::u1210 {

inline Addr GameAddr() {
    Addr a;
    a.serverWorld = 0x023809DC;
    a.serverWorldVt = 0x02193BE8;
    a.subLevelType = 0x023FBE40;
    a.subLevelVt = 0x021967B0;
    a.subWorldRefVt = 0x02078AA4;
    a.subWorldDataVt = 0x02078A94;
    a.busVt = 0x02079408;
    a.descriptorVt = 0x02077C9C;
    a.sequenceDataVt = 0x02077CA4;
    a.sequenceVt = 0x0207B3D0;
    a.hubDataVt = 0x02077584;
    a.hubVt = 0x0207AA30;
    a.refDataVt = 0x02077A48;
    a.triggerDataVt = 0x020B060C;
    a.triggerVt = 0x0219BBC0;
    a.obbDataVt = 0x02078974;
    a.eventVt = 0x02078D98;
    a.bridgeVt = 0x02078EA0;
    a.fire = 0x00549430;
    a.triggerFire = 0x00EF6230;
    a.netSendPointer = 0x0234F538;
    a.netSend = 0x00E9E100;
    a.clientWorld = 0x02374EB0;
    a.clientWorldVt = 0x02170990;
    a.serverModelVt = 0x021A0310;
    a.serverModelType = 0x023FDD5C;
    a.clientModelVt = 0x0217F2F0;
    a.clientModelType = 0x023F943C;
    a.modelDataVt = 0x020B0924;
    a.refBusVt = 0x02079460;
    return a;
}

constexpr CodeRow kCode[] = {
    {0x00549430, 53, 0x3DBA0618AE9ACF78ull, "the event fire (an EntityEvent built, the bus's slot 6 called)"},
    {0x00554190, 5, 0x3CFE89BE32E98C31ull, "the connected bus's slot 6 (on to its dispatch)"},
    {0x00552E20, 481, 0xFF0660772CF2AF9Bull, "the bus's dispatch (the connections found, sent to the client, delivered)"},
    {0x00551D40, 115, 0x337E7C354C9D39BFull, "the bus's delivery to a target"},
    {0x0054CD80, 204, 0x86E7880017F39650ull, "the bus's connection table's search"},
    {0x0054CFE0, 63, 0x9BA4E965E31D9B5Dull, "the bus's target table's search"},
    {0x0054F850, 100, 0x421EC2F9161C9805ull, "the bus bridge's forward (only its own interface's events)"},
    {0x0057AF70, 174, 0x062BDB884930A171ull, "SequenceEntity's event handler (Start)"},
    {0x00575580, 77, 0x32F10A8C0411E4EDull, "a sequence's play asked"},
    {0x00574790, 100, 0x3D54BC44225BE38Dull, "the sequence manager's queue"},
    {0x00E9E100, 440, 0x050E804850DEBFEDull, "the server's networked event send"},
    {0x00EF6230, 284, 0x1D3DD7B3BF297C92ull, "the area trigger's fire (its delay, its run-once, its event out)"},
    {0x012945D0, 61, 0xE5F00B2F94733FE7ull, "an entity's disable (the run-once's)"},
    {0x00EF70E0, 222, 0xF685A9D40BDA9DA2ull, "the area trigger's disable (its slot 39)"},
    {0x012985C0, 77, 0xBD6A2CE475706A6Aull, "an entity's own disable"},
    {0x005461E0, 24, 0x2640302D80421EEEull, "an event sent from an entity"},
    {0x00549210, 49, 0xCFADB6F28B573003ull, "the event fire (its OnDisabled)"},
    {0x012984B0, 68, 0xEB46C92FDC12608Full, "an entity's update switch"},
    {0x01298500, 108, 0x3884C449AC6E7DE1ull, "an entity's event handler (Enable, Disable)"},
    {0x00EF4960, 72, 0x587E71434FDBAA8Aull, "the area trigger's enable (its slot 38)"},
    {0x01294260, 64, 0x868C43EEE2B1D72Aull, "an entity's transform (its slot 20: its +0x1C, or with bit 0x40000 of +8 the indexed rows)"},
    {0x012942A0, 15, 0x2F33CCC276CC9429ull, "an entity's slot 21 (its setTransform, on to 0118C980)"},
    {0x0128FB20, 117, 0xB8D1D2690E985C40ull, "an entity's setTransform (the new rows written where its slot 20 reads them)"},
    {0x00F4B830, 172, 0x247683F86F8E8D02ull, "the server's static model's property change (its BlueprintTransform set; +0x10 its bus, +0x14 its data)"},
    {0x00DD7ED0, 293, 0x3F1F6DB32BC1AC64ull, "the client's static model's property change (its BlueprintTransform set)"},
    {0x00556BA0, 186, 0x508259AE7E4D45ACull, "a reference's bus chosen (an ObjectBlueprint's a bus of its own, a WorldPartData's its parent's)"},
    {0x00555B10, 233, 0xB7A19C571EA297DCull, "a reference's own bus made (+8 its parent, +0x18 its reference, +0x1C its object)"},
    {0x00549810, 87, 0x04F7729F857ED67Full, "a reference's own bus's property target passed up to its parent (its slot 18)"},
    {0x00555D10, 95, 0xCFD4DA6F356589E1ull, "a world's entity kept by its class (each class's segments, the enabled first)"},
    {0x00CB0640, 84, 0xE654BB73ECBAF7E6ull, "the client's world's constructor (its pointer at 023813A0, its vtable)"},
};
constexpr SlotRow kSlots[] = {
    {0x02079408 + 0x18, 0x00554190, "the connected bus's slot 6"},
    {0x02079408 + 0x40, 0x00551DC0, "the connected bus's slot 16 (its getEntity)"},
    {0x0207B3D0 + 0x10, 0x0057AF70, "SequenceEntity's slot 4"},
    {0x0219BBC0 + 0x10, 0x01298500, "the area trigger's slot 4"},
    {0x0219BBC0 + 0x78, 0x00EFAED0, "the area trigger's slot 30 (its update)"},
    {0x0219BBC0 + 0x98, 0x00EF4960, "the area trigger's slot 38"},
    {0x0219BBC0 + 0x9C, 0x00EF70E0, "the area trigger's slot 39"},
    {0x0206A510, 0x00000000, "the trigger fire's 0.0 (no delay)"},
    {0x021A0310 + 0x04, 0x00F4B830, "the server's static model's slot 1"},
    {0x021A0310 + 0x50, 0x01294260, "the server's static model's slot 20 (its transform)"},
    {0x021A0310 + 0x54, 0x012942A0, "the server's static model's slot 21 (its setTransform)"},
    {0x0217F2F0 + 0x04, 0x00DD7ED0, "the client's static model's slot 1"},
    {0x0217F2F0 + 0x50, 0x01294260, "the client's static model's slot 20 (its transform)"},
    {0x0217F2F0 + 0x54, 0x012942A0, "the client's static model's slot 21 (its setTransform)"},
    {0x02079460 + 0x48, 0x00549810, "a reference's own bus's slot 18"},
};
constexpr NameRow kNames[] = {
    {0x021967B0, "ServerSubLevelEntity"},
    {0x02078AA4, "SubWorldReferenceObjectData"},
    {0x02078A94, "SubWorldData"},
    {0x02077C9C, "InterfaceDescriptorData"},
    {0x02077CA4, "SequenceEntityData"},
    {0x0207B3D0, "SequenceEntity"},
    {0x02077584, "TransformHubEntityData"},
    {0x0207AA30, "TransformHubEntity"},
    {0x02077A48, "ReferenceObjectData"},
    {0x020B060C, "GeometryTriggerEntityData"},
    {0x0219BBC0, "ServerAreaTriggerEntity"},
    {0x02078974, "OBBData"},
    {0x02078D98, "EntityEvent"},
    {0x02078EA0, "EntityBusBridge"},
    {0x021A0310, "ServerStaticModelEntity"},
    {0x0217F2F0, "ClientStaticModelEntity"},
    {0x020B0924, "StaticModelEntityData"},
};
inline Table GameTable() {
    return {kCode, static_cast<int>(sizeof(kCode) / sizeof(kCode[0])), kSlots, static_cast<int>(sizeof(kSlots) / sizeof(kSlots[0])), kNames,
            static_cast<int>(sizeof(kNames) / sizeof(kNames[0]))};
}

}  // namespace levelfix::u1210
