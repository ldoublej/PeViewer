#include "relocations.h"

#include <cstddef>
#include <cstring>
#include <utility>

#include "detail/parse_utils.h"
#include "pe_module.h"

using namespace PeParseDetail;

namespace {
using Code = ParseError::Code;

// Relocation entries are small; this keeps the result bounded for malformed input.
constexpr quint32 MaxRelocations = 1000000;
}  // namespace

bool RelocationEntry::isAbsolute() const { return m_type == IMAGE_REL_BASED_ABSOLUTE; }

void Relocations::parse(const PeDataSource& source, const PeModule& file) {
    const auto dir = directory(file, IMAGE_DIRECTORY_ENTRY_BASERELOC);
    if (!dir) {
        m_blocks.clear();
        m_present = false;
        return;
    }

    std::vector<RelocationBlock> blocks;
    quint64 offset = 0;
    quint64 entryCount = 0;
    while (offset < dir->Size) {
        const quint64 remaining = dir->Size - offset;
        if (remaining < sizeof(IMAGE_BASE_RELOCATION)) {
            fail(Code::InvalidDirectory,
                 QStringLiteral("Base relocation block header exceeds the directory"),
                 file.rvaToFileOffset(addRva(dir->VirtualAddress, offset)));
        }

        const QByteArray headerBytes = readBytesAtRva(
            source, file, addRva(dir->VirtualAddress, offset), sizeof(IMAGE_BASE_RELOCATION));
        IMAGE_BASE_RELOCATION header{};
        std::memcpy(&header, headerBytes.constData(), sizeof(header));

        if (header.SizeOfBlock < sizeof(IMAGE_BASE_RELOCATION) || header.SizeOfBlock > remaining) {
            fail(Code::InvalidDirectory,
                 QStringLiteral("Invalid base relocation block size %1").arg(header.SizeOfBlock),
                 file.rvaToFileOffset(addRva(dir->VirtualAddress, offset)));
        }
        const quint32 entryBytes =
            static_cast<quint32>(header.SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION));
        if (entryBytes % sizeof(quint16) != 0) {
            fail(Code::InvalidDirectory,
                 QStringLiteral("Base relocation block has a partial entry"),
                 file.rvaToFileOffset(addRva(dir->VirtualAddress, offset)));
        }
        const quint32 count = entryBytes / sizeof(quint16);
        if (count > MaxRelocations || entryCount > MaxRelocations - count) {
            fail(Code::LimitExceeded, QStringLiteral("Base relocation count exceeds parser limit"),
                 file.rvaToFileOffset(addRva(dir->VirtualAddress, offset)));
        }

        RelocationBlock block;
        block.m_virtualAddress = header.VirtualAddress;
        block.m_sizeOfBlock = header.SizeOfBlock;
        block.m_entries.reserve(count);
        if (count) {
            const QByteArray entryBytesData = readBytesAtRva(
                source, file, addRva(dir->VirtualAddress, offset + sizeof(IMAGE_BASE_RELOCATION)),
                entryBytes);
            for (quint32 index = 0; index < count; ++index) {
                quint16 typeOffset = 0;
                std::memcpy(&typeOffset, entryBytesData.constData() + index * sizeof(quint16),
                            sizeof(typeOffset));
                RelocationEntry entry;
                entry.m_type = typeOffset >> 12;
                entry.m_offset = typeOffset & 0x0fff;
                entry.m_rva = addRva(header.VirtualAddress, entry.m_offset);
                block.m_entries.push_back(entry);
            }
        }
        entryCount += count;
        blocks.push_back(std::move(block));
        offset += header.SizeOfBlock;
    }

    m_blocks = std::move(blocks);
    m_present = true;
}
