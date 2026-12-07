#include "disassembly_table_model.h"

#include <QCoreApplication>
#include <QSet>
#include <QStringList>
#include <utility>

namespace {
QString formatFixed(quint64 value, int digits) {
    return QString::number(value, 16).toUpper().rightJustified(digits, QLatin1Char('0'));
}

QString formatBytes(const QByteArray& bytes) {
    QString text;
    text.reserve(bytes.size() * 3);
    for (int index = 0; index < bytes.size(); ++index) {
        if (index != 0) {
            text += QLatin1Char(' ');
        }
        text += QString::number(static_cast<quint8>(bytes.at(index)), 16)
                    .toUpper()
                    .rightJustified(2, QLatin1Char('0'));
    }
    return text;
}

QSet<QString> makeRegisters() {
    QSet<QString> names = {
        QStringLiteral("al"),   QStringLiteral("ah"),   QStringLiteral("ax"),
        QStringLiteral("bl"),   QStringLiteral("bh"),   QStringLiteral("bx"),
        QStringLiteral("cl"),   QStringLiteral("ch"),   QStringLiteral("cx"),
        QStringLiteral("dl"),   QStringLiteral("dh"),   QStringLiteral("dx"),
        QStringLiteral("si"),   QStringLiteral("di"),   QStringLiteral("bp"),
        QStringLiteral("sp"),   QStringLiteral("eax"),  QStringLiteral("ebx"),
        QStringLiteral("ecx"),  QStringLiteral("edx"),  QStringLiteral("esi"),
        QStringLiteral("edi"),  QStringLiteral("ebp"),  QStringLiteral("esp"),
        QStringLiteral("rax"),  QStringLiteral("rbx"),  QStringLiteral("rcx"),
        QStringLiteral("rdx"),  QStringLiteral("rsi"),  QStringLiteral("rdi"),
        QStringLiteral("rbp"),  QStringLiteral("rsp"),  QStringLiteral("rip"),
        QStringLiteral("eip"),  QStringLiteral("ip"),   QStringLiteral("cs"),
        QStringLiteral("ds"),   QStringLiteral("es"),   QStringLiteral("fs"),
        QStringLiteral("gs"),   QStringLiteral("ss"),   QStringLiteral("eflags"),
        QStringLiteral("rflags")};
    for (int index = 8; index <= 15; ++index) {
        names.insert(QStringLiteral("r%1").arg(index));
        names.insert(QStringLiteral("r%1d").arg(index));
        names.insert(QStringLiteral("r%1w").arg(index));
        names.insert(QStringLiteral("r%1b").arg(index));
    }
    for (int index = 0; index <= 15; ++index) {
        names.insert(QStringLiteral("xmm%1").arg(index));
        names.insert(QStringLiteral("ymm%1").arg(index));
        names.insert(QStringLiteral("zmm%1").arg(index));
    }
    return names;
}

const QSet<QString>& registers() {
    static const QSet<QString> names = makeRegisters();
    return names;
}

const QSet<QString>& prefixes() {
    static const QSet<QString> names = {
        QStringLiteral("byte"),      QStringLiteral("word"),      QStringLiteral("dword"),
        QStringLiteral("qword"),     QStringLiteral("tbyte"),     QStringLiteral("xmmword"),
        QStringLiteral("ymmword"),   QStringLiteral("zmmword"),   QStringLiteral("ptr"),
        QStringLiteral("near"),      QStringLiteral("far"),       QStringLiteral("short"),
        QStringLiteral("offset"),    QStringLiteral("rel"),       QStringLiteral("abs"),
        QStringLiteral("lock"),      QStringLiteral("rep"),       QStringLiteral("repe"),
        QStringLiteral("repne"),     QStringLiteral("segment")};
    return names;
}

InstructionTokenKind classifyWord(const QString& word) {
    const QString lower = word.toLower();
    if (registers().contains(lower)) {
        return InstructionTokenKind::Register;
    }
    if (prefixes().contains(lower)) {
        return InstructionTokenKind::Prefix;
    }
    if (lower.startsWith(QStringLiteral("sub_")) ||
        lower.startsWith(QStringLiteral("loc_")) ||
        lower.startsWith(QStringLiteral("off_")) ||
        lower.startsWith(QStringLiteral("unk_")) ||
        lower.startsWith(QStringLiteral("__")) || word.contains(QLatin1Char('!')) ||
        word.contains(QLatin1Char('.'))) {
        return InstructionTokenKind::Symbol;
    }
    return InstructionTokenKind::Plain;
}

bool isHexDigit(QChar character) {
    return character.isDigit() ||
           (character >= QLatin1Char('a') && character <= QLatin1Char('f')) ||
           (character >= QLatin1Char('A') && character <= QLatin1Char('F'));
}

QVector<InstructionToken> tokenizeInstruction(const QString& text) {
    QVector<InstructionToken> tokens;
    const int length = text.size();
    int index = 0;

    while (index < length && text.at(index).isSpace()) {
        ++index;
    }
    if (index > 0) {
        tokens.push_back({text.left(index), InstructionTokenKind::Plain});
    }
    if (index >= length) {
        return tokens;
    }

    const int mnemonicStart = index;
    while (index < length && !text.at(index).isSpace()) {
        ++index;
    }
    tokens.push_back(
        {text.mid(mnemonicStart, index - mnemonicStart), InstructionTokenKind::Mnemonic});

    while (index < length) {
        const QChar character = text.at(index);
        if (character.isSpace()) {
            const int start = index;
            while (index < length && text.at(index).isSpace()) {
                ++index;
            }
            tokens.push_back({text.mid(start, index - start), InstructionTokenKind::Plain});
            continue;
        }

        if (character == QLatin1Char('"') || character == QLatin1Char('\'')) {
            const QChar quote = character;
            const int start = index++;
            while (index < length && text.at(index) != quote) {
                ++index;
            }
            if (index < length) {
                ++index;
            }
            tokens.push_back({text.mid(start, index - start), InstructionTokenKind::Symbol});
            continue;
        }

        if (character.isLetter() || character == QLatin1Char('_')) {
            const int start = index;
            while (index < length) {
                const QChar current = text.at(index);
                if (!(current.isLetterOrNumber() || current == QLatin1Char('_') ||
                      current == QLatin1Char('!') || current == QLatin1Char('.') ||
                      current == QLatin1Char('@'))) {
                    break;
                }
                ++index;
            }
            const QString word = text.mid(start, index - start);
            tokens.push_back({word, classifyWord(word)});
            continue;
        }

        if (character.isDigit()) {
            const int start = index;
            if (index + 1 < length && character == QLatin1Char('0') &&
                (text.at(index + 1) == QLatin1Char('x') ||
                 text.at(index + 1) == QLatin1Char('X'))) {
                index += 2;
                while (index < length && isHexDigit(text.at(index))) {
                    ++index;
                }
            } else {
                while (index < length && text.at(index).isDigit()) {
                    ++index;
                }
            }
            tokens.push_back({text.mid(start, index - start), InstructionTokenKind::Number});
            continue;
        }

        tokens.push_back({QString(character), InstructionTokenKind::Punctuation});
        ++index;
    }

    return tokens;
}
}  // namespace

DisassemblyTableModel::DisassemblyTableModel(QObject* parent) : QAbstractTableModel(parent) {}

int DisassemblyTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_lines.size());
}

int DisassemblyTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant DisassemblyTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_lines.size()) {
        return {};
    }

    const int row = index.row();
    const DisassemblyLine& line = m_lines.at(row);
    switch (role) {
        case Qt::DisplayRole:
            switch (index.column()) {
                case AddressColumn:
                    return formattedAddress(line);
                case BytesColumn:
                    return m_bytesText.at(row);
                case InstructionColumn:
                    return line.instruction;
                case CommentColumn:
                    return line.comment;
                default:
                    return {};
            }
        case Qt::ToolTipRole:
            switch (index.column()) {
                case AddressColumn:
                    return QStringLiteral("RVA 0x%1\nVA 0x%2")
                        .arg(formatFixed(line.address, 8),
                             formatFixed(m_imageBase + line.address,
                                         m_imageBase > 0xFFFFFFFFULL ? 16 : 8));
                case BytesColumn:
                    return m_bytesText.at(row);
                case InstructionColumn:
                    return line.instruction;
                case CommentColumn:
                    return line.comment;
                default:
                    return {};
            }
        case Qt::TextAlignmentRole:
            return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
        case AddressRole:
            return QVariant::fromValue<qulonglong>(line.address);
        case BytesRole:
            return line.bytes;
        case InstructionRole:
            return line.instruction;
        case CommentRole:
            return line.comment;
        case MarkerRole:
            return static_cast<int>(line.marker);
        case HighlightedRole:
            return row == m_highlightedRow;
        default:
            return {};
    }
}

QVariant DisassemblyTableModel::headerData(int section, Qt::Orientation orientation,
                                           int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
        case AddressColumn:
            return QCoreApplication::translate("DisassemblyTableModel", "Address");
        case BytesColumn:
            return QCoreApplication::translate("DisassemblyTableModel", "Bytes");
        case InstructionColumn:
            return QCoreApplication::translate("DisassemblyTableModel", "Instruction");
        case CommentColumn:
            return QCoreApplication::translate("DisassemblyTableModel", "Comment");
        default:
            return {};
    }
}

Qt::ItemFlags DisassemblyTableModel::flags(const QModelIndex& index) const {
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

void DisassemblyTableModel::setLines(QVector<DisassemblyLine> lines) {
    beginResetModel();
    m_lines = std::move(lines);
    m_bytesText.clear();
    m_bytesText.reserve(m_lines.size());
    for (DisassemblyLine& line : m_lines) {
        if (line.tokens.isEmpty() && !line.instruction.isEmpty()) {
            line.tokens = tokenizeInstruction(line.instruction);
        }
        m_bytesText.append(formatBytes(line.bytes));
    }
    m_highlightedRow = -1;
    endResetModel();
}

void DisassemblyTableModel::setAddressMode(AddressMode mode) {
    if (m_addressMode == mode) {
        return;
    }
    m_addressMode = mode;
    if (!m_lines.isEmpty()) {
        const QVector<int> roles = {Qt::DisplayRole, Qt::ToolTipRole};
        Q_EMIT dataChanged(index(0, AddressColumn), index(rowCount() - 1, AddressColumn), roles);
    }
}

void DisassemblyTableModel::setImageBase(quint64 imageBase) {
    if (m_imageBase == imageBase) {
        return;
    }
    m_imageBase = imageBase;
    if (!m_lines.isEmpty()) {
        const QVector<int> roles = {Qt::DisplayRole, Qt::ToolTipRole};
        Q_EMIT dataChanged(index(0, AddressColumn), index(rowCount() - 1, AddressColumn), roles);
    }
}

void DisassemblyTableModel::setHighlightedRow(int row) {
    if (row >= m_lines.size()) {
        row = -1;
    }
    if (row < -1 || row == m_highlightedRow) {
        return;
    }

    const int previous = m_highlightedRow;
    m_highlightedRow = row;
    const auto notifyRow = [this](int changedRow) {
        if (changedRow >= 0 && changedRow < m_lines.size()) {
            Q_EMIT dataChanged(index(changedRow, 0), index(changedRow, ColumnCount - 1));
        }
    };
    notifyRow(previous);
    notifyRow(m_highlightedRow);
}

const DisassemblyLine* DisassemblyTableModel::lineAt(int row) const {
    if (row < 0 || row >= m_lines.size()) {
        return nullptr;
    }
    return &m_lines.at(row);
}

QString DisassemblyTableModel::formattedAddress(const DisassemblyLine& line) const {
    if (m_addressMode == AddressMode::Rva) {
        return formatFixed(line.address, 8);
    }
    const int digits = m_imageBase > 0xFFFFFFFFULL ? 16 : 8;
    return formatFixed(m_imageBase + line.address, digits);
}
