#pragma once

#include <QAbstractTableModel>
#include <QByteArray>
#include <QString>
#include <QVector>
#include <QtGlobal>

// Visual marker rendered in the address gutter.
enum class DisassemblyMarker : quint8 {
    None,
    EntryPoint,
    Relocation,
    Bookmark
};

// Token kind used by the table delegate for instruction syntax coloring.
enum class InstructionTokenKind : quint8 {
    Plain,
    Mnemonic,
    Register,
    Number,
    Symbol,
    Prefix,
    Punctuation,
    Invalid
};

// One already-formatted token of an instruction.
struct InstructionToken {
    QString text;
    InstructionTokenKind kind = InstructionTokenKind::Plain;
};

// One row of the disassembly table. address is an RVA; the model adds imageBase
// when VA display mode is selected.
struct DisassemblyLine {
    quint64 address = 0;
    QByteArray bytes;
    QString instruction;
    QString comment;
    DisassemblyMarker marker = DisassemblyMarker::None;
    QVector<InstructionToken> tokens;
};

// Read-only table model for the disassembly listing. It deliberately knows nothing
// about the disassembly engine; callers provide fully formatted lines.
class DisassemblyTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum class AddressMode : quint8 { Rva, Va };

    enum Column : quint8 {
        AddressColumn,
        BytesColumn,
        InstructionColumn,
        CommentColumn,
        ColumnCount
    };

    enum Role : int {
        AddressRole = Qt::UserRole + 1,
        BytesRole,
        InstructionRole,
        CommentRole,
        MarkerRole,
        HighlightedRole
    };

    explicit DisassemblyTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    void setLines(QVector<DisassemblyLine> lines);
    void setAddressMode(AddressMode mode);
    AddressMode addressMode() const { return m_addressMode; }
    void setImageBase(quint64 imageBase);
    quint64 imageBase() const { return m_imageBase; }

    void setHighlightedRow(int row);
    int highlightedRow() const { return m_highlightedRow; }

    const DisassemblyLine* lineAt(int row) const;
    QString formattedAddress(const DisassemblyLine& line) const;

private:
    QVector<DisassemblyLine> m_lines;
    QVector<QString> m_bytesText;
    AddressMode m_addressMode = AddressMode::Rva;
    quint64 m_imageBase = 0;
    int m_highlightedRow = -1;
};
