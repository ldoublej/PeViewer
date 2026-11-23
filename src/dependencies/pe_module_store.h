#pragma once

#include <QHash>
#include <QString>
#include <cstddef>
#include <memory>
#include <vector>

class PeDataSource;
class PeModule;

// Owns the data sources and parsed modules created while resolving dependencies.
// Entries are keyed by locator identity and never move, so every PeModule* returned
// by load() stays valid until clear() or destruction.
class PeModuleStore {
public:
    PeModuleStore();
    ~PeModuleStore();

    Q_DISABLE_COPY_MOVE(PeModuleStore)

    // Takes ownership of source, parses it and returns the stored PeModule.
    // - Same identity already present: returns the existing PeModule, discards source.
    // - Parse failure: throws ParseError/PeDataSourceError, nothing is retained.
    // - Empty identity or null source: throws std::invalid_argument.
    const PeModule* load(const QString& identity, std::unique_ptr<PeDataSource> source);

    // Both return nullptr/false for identities that were never loaded successfully.
    const PeModule* find(const QString& identity) const;
    bool contains(const QString& identity) const;
    std::size_t size() const;

    // Invalidates every PeModule* previously returned by this store.
    void clear();

private:
    struct Entry;
    std::vector<std::unique_ptr<Entry>> m_storage;  // Stable PeModule addresses.
    QHash<QString, Entry*> m_index;
};
