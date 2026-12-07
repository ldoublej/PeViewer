#include "disassembly_table_delegate.h"

#include "disassembly_table_model.h"

#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPalette>
#include <QStyle>
#include <QStyleOptionViewItem>

namespace {
constexpr int kRowHeight = 24;
constexpr int kGutterWidth = 20;
constexpr int kTextPadding = 8;
constexpr int kBarWidth = 3;

QColor mixColor(const QColor& from, const QColor& to, qreal ratio) {
    const qreal inverse = 1.0 - ratio;
    return QColor::fromRgbF(from.redF() * inverse + to.redF() * ratio,
                            from.greenF() * inverse + to.greenF() * ratio,
                            from.blueF() * inverse + to.blueF() * ratio);
}

bool isDarkPalette(const QPalette& palette) {
    return palette.color(QPalette::Base).lightness() < 128;
}

QColor highlightColor(const QPalette& palette) {
    return isDarkPalette(palette) ? QColor(0xFB, 0xBF, 0x24) : QColor(0xD9, 0x77, 0x06);
}

QColor markerColor(DisassemblyMarker marker, const QPalette& palette) {
    const bool dark = isDarkPalette(palette);
    switch (marker) {
        case DisassemblyMarker::EntryPoint:
            return dark ? QColor(0x81, 0xC7, 0x84) : QColor(0x2E, 0x7D, 0x32);
        case DisassemblyMarker::Relocation:
            return dark ? QColor(0xFB, 0xBF, 0x24) : QColor(0xD9, 0x77, 0x06);
        case DisassemblyMarker::Bookmark:
            return dark ? QColor(0x7C, 0xB7, 0xFF) : QColor(0x2F, 0x6F, 0xBF);
        case DisassemblyMarker::None:
            break;
    }
    return palette.color(QPalette::Text);
}

QString markerLetter(DisassemblyMarker marker) {
    switch (marker) {
        case DisassemblyMarker::EntryPoint:
            return QStringLiteral("E");
        case DisassemblyMarker::Relocation:
            return QStringLiteral("R");
        case DisassemblyMarker::Bookmark:
            return QStringLiteral("B");
        case DisassemblyMarker::None:
            break;
    }
    return {};
}

QColor syntaxColor(InstructionTokenKind kind, const QPalette& palette) {
    const bool dark = isDarkPalette(palette);
    switch (kind) {
        case InstructionTokenKind::Mnemonic:
            return palette.color(QPalette::Text);
        case InstructionTokenKind::Register:
            return dark ? QColor(0x7C, 0xB7, 0xFF) : QColor(0x2F, 0x6F, 0xBF);
        case InstructionTokenKind::Number:
            return dark ? QColor(0xFF, 0xB8, 0x6C) : QColor(0xA8, 0x57, 0x00);
        case InstructionTokenKind::Symbol:
            return dark ? QColor(0x7F, 0xD6, 0xB0) : QColor(0x1E, 0x7A, 0x5A);
        case InstructionTokenKind::Prefix:
            return dark ? QColor(0xC4, 0xB5, 0xFD) : QColor(0x6B, 0x5B, 0xD2);
        case InstructionTokenKind::Invalid:
            return dark ? QColor(0xFF, 0x8A, 0x80) : QColor(0xC6, 0x28, 0x28);
        case InstructionTokenKind::Punctuation:
        case InstructionTokenKind::Plain:
            break;
    }
    return palette.color(QPalette::Text);
}

bool looksLikeSymbol(const QString& text) {
    return text.contains(QLatin1Char('!')) || text.startsWith(QStringLiteral("sub_")) ||
           text.startsWith(QStringLiteral("loc_")) || text.startsWith(QStringLiteral("__")) ||
           text.startsWith(QLatin1Char('"')) || text.startsWith(QLatin1Char('\''));
}

QColor commentColor(const QString& text, const QPalette& palette) {
    if (looksLikeSymbol(text)) {
        return syntaxColor(InstructionTokenKind::Symbol, palette);
    }
    return mixColor(palette.color(QPalette::Text), palette.color(QPalette::Base), 0.35);
}

void drawTextLine(QPainter* painter, const QRect& rect, const QFont& font, const QColor& color,
                  const QString& text) {
    if (rect.width() <= 0) {
        return;
    }
    const QFontMetrics metrics(font);
    const QString elided = metrics.elidedText(text, Qt::ElideRight, rect.width());
    painter->setFont(font);
    painter->setPen(color);
    painter->drawText(rect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, elided);
}

void drawInstruction(QPainter* painter, const QRect& rect, const QFont& baseFont,
                     const QPalette& palette, const DisassemblyLine& line) {
    if (line.tokens.isEmpty()) {
        drawTextLine(painter, rect, baseFont, palette.color(QPalette::Text), line.instruction);
        return;
    }

    QFont boldFont = baseFont;
    boldFont.setBold(true);
    const QFontMetrics normalMetrics(baseFont);
    const QFontMetrics boldMetrics(boldFont);
    const int baseline =
        rect.top() + (rect.height() - normalMetrics.height()) / 2 + normalMetrics.ascent();
    const int right = rect.right();
    int x = rect.left();

    for (const InstructionToken& token : line.tokens) {
        const bool bold = token.kind == InstructionTokenKind::Mnemonic;
        const QFontMetrics& metrics = bold ? boldMetrics : normalMetrics;
        const int width = metrics.horizontalAdvance(token.text);
        if (x + width > right) {
            painter->setFont(baseFont);
            painter->setPen(palette.color(QPalette::Text));
            painter->drawText(QPoint(x, baseline), QStringLiteral("..."));
            return;
        }
        if (!token.text.trimmed().isEmpty()) {
            painter->setFont(bold ? boldFont : baseFont);
            painter->setPen(syntaxColor(token.kind, palette));
            painter->drawText(QPoint(x, baseline), token.text);
        }
        x += width;
    }
}

void drawMarker(QPainter* painter, const QRect& rect, DisassemblyMarker marker,
                const QPalette& palette, const QFont& font) {
    if (marker == DisassemblyMarker::None) {
        return;
    }

    const QColor color = markerColor(marker, palette);
    const QRect badge(rect.left() + kBarWidth + 2, rect.top() + 4, 14, rect.height() - 8);
    QColor background = color;
    background.setAlpha(45);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(background);
    painter->drawRoundedRect(badge, 3, 3);

    QFont badgeFont = font;
    if (badgeFont.pointSizeF() > 0) {
        badgeFont.setPointSizeF(qMax(6.0, badgeFont.pointSizeF() - 1.5));
    } else {
        badgeFont.setPixelSize(9);
    }
    badgeFont.setBold(true);
    painter->setFont(badgeFont);
    painter->setPen(color);
    painter->drawText(badge, Qt::AlignCenter, markerLetter(marker));
    painter->restore();
}
}  // namespace

DisassemblyTableDelegate::DisassemblyTableDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void DisassemblyTableDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                                     const QModelIndex& index) const {
    const auto* model = qobject_cast<const DisassemblyTableModel*>(index.model());
    if (!model) {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }

    const QPalette& palette = option.palette;
    const DisassemblyLine* line = model->lineAt(index.row());
    const bool enabled = (option.state & QStyle::State_Enabled) != 0;
    const bool selected = (option.state & QStyle::State_Selected) != 0;
    const bool highlighted = model->highlightedRow() == index.row();
    const QPalette::ColorGroup group = enabled ? QPalette::Active : QPalette::Disabled;
    const QColor textColor = palette.color(group, QPalette::Text);
    const QColor baseColor = palette.color(QPalette::Base);

    QColor background = baseColor;
    if ((index.row() % 2) != 0) {
        background = mixColor(background, textColor, 0.035);
    }
    if (selected) {
        background = mixColor(background, palette.color(QPalette::Highlight), 0.30);
    }
    if (highlighted) {
        background = mixColor(background, highlightColor(palette), 0.28);
    }

    painter->save();
    painter->fillRect(option.rect, background);
    painter->setClipRect(option.rect);

    if (index.column() == DisassemblyTableModel::AddressColumn) {
        if (highlighted) {
            painter->fillRect(
                QRect(option.rect.left(), option.rect.top(), kBarWidth, option.rect.height()),
                highlightColor(palette));
        } else if (selected) {
            painter->fillRect(QRect(option.rect.left(), option.rect.top(), 2, option.rect.height()),
                              palette.color(QPalette::Highlight));
        }
        if (line) {
            drawMarker(painter, option.rect, line->marker, palette, option.font);
        }
    }

    const int leftPadding = index.column() == DisassemblyTableModel::AddressColumn
                                ? kGutterWidth + kTextPadding
                                : kTextPadding;
    const QRect textRect = option.rect.adjusted(leftPadding, 0, -kTextPadding, 0);
    if (line && textRect.width() > 0) {
        switch (index.column()) {
            case DisassemblyTableModel::AddressColumn:
                drawTextLine(painter, textRect, option.font,
                             mixColor(textColor, baseColor, 0.18),
                             model->formattedAddress(*line));
                break;
            case DisassemblyTableModel::BytesColumn:
                drawTextLine(painter, textRect, option.font,
                             mixColor(textColor, baseColor, 0.45),
                             model->data(index, Qt::DisplayRole).toString());
                break;
            case DisassemblyTableModel::InstructionColumn:
                drawInstruction(painter, textRect, option.font, palette, *line);
                break;
            case DisassemblyTableModel::CommentColumn:
                drawTextLine(painter, textRect, option.font,
                             commentColor(line->comment, palette), line->comment);
                break;
            default:
                break;
        }
    }

    painter->restore();
}

QSize DisassemblyTableDelegate::sizeHint(const QStyleOptionViewItem& option,
                                         const QModelIndex& index) const {
    Q_UNUSED(option)
    Q_UNUSED(index)
    return QSize(0, kRowHeight);
}
