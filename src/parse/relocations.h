#pragma once

#include <QtGlobal>
#include <vector>

class PeDataSource;
class PeModule;

// One entry from the PE base relocation table. The type is the high nibble of
// IMAGE_REL_BASED_* and the offset is relative to the block's page RVA.
class RelocationEntry {
public:
    quint16 type() const { return m_type; }
    quint16 offset() const { return m_offset; }
    quint32 rva() const { return m_rva; }
    bool isAbsolute() const;

private:
    friend class Relocations;
    quint16 m_type = 0;
    quint16 m_offset = 0;
    quint32 m_rva = 0;
};

// IMAGE_BASE_RELOCATION block plus its TypeOffset entries.
class RelocationBlock {
public:
    quint32 virtualAddress() const { return m_virtualAddress; }
    quint32 sizeOfBlock() const { return m_sizeOfBlock; }
    const std::vector<RelocationEntry>& entries() const { return m_entries; }

private:
    friend class Relocations;
    quint32 m_virtualAddress = 0;
    quint32 m_sizeOfBlock = 0;
    std::vector<RelocationEntry> m_entries;
};

// Parsed IMAGE_DIRECTORY_ENTRY_BASERELOC table.
class Relocations {
public:
    Relocations() = default;

    // Missing directory clears the result; malformed input propagates ParseError.
    void parse(const PeDataSource& source, const PeModule& file);
    bool isPresent() const { return m_present; }
    const std::vector<RelocationBlock>& blocks() const { return m_blocks; }

private:
    Q_DISABLE_COPY_MOVE(Relocations)
    std::vector<RelocationBlock> m_blocks;
    bool m_present = false;
};
