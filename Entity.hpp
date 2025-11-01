// Entity.hpp
#pragma once
#include "game/Offsets.hpp"
#include "Structs.hpp"
#include "Memory/Interface.hpp"

inline uint64_t GetEntityById(uint64_t Entity, uint64_t BaseAddr)
{
	uint64_t EntityList = BaseAddr + OFF_ENTITY_LIST;
	uint64_t BaseEntity = I::Read<uint64_t>(EntityList);

	if (!BaseEntity)
		return 0;

	return I::Read<uint64_t>(EntityList + (Entity << 5));
}