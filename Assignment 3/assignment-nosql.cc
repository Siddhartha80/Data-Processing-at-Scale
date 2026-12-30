// General Libraries
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include "csv.hpp"

// RocksDB Libraries
#include <rocksdb/db.h>
#include <rocksdb/options.h>


// Namespaces
using namespace std;
using ROCKSDB_NAMESPACE::DB;
using ROCKSDB_NAMESPACE::DBOptions;
using ROCKSDB_NAMESPACE::Options;
using ROCKSDB_NAMESPACE::Status;
using ROCKSDB_NAMESPACE::WriteBatch;
using ROCKSDB_NAMESPACE::WriteOptions;
using ROCKSDB_NAMESPACE::ReadOptions;
using ROCKSDB_NAMESPACE::Slice;


// Function to create a kvs
DB* create_kvs(const string& csv_file_path, const string& db_path) {

    // Open the csv file
    csv::CSVReader reader(csv_file_path);
    csv::CSVRow row;

    // Get the headers
    vector<string> header = reader.get_col_names();

    #if 0
        /* Something that can help figure out some of the parsing through the data
        To print, you need to implement the main function and add a new rule to the Makefile
        However, just going over the general logic of this code block should be helpful
        in addition to the documentation of csv.hpp */
        int col_no = 0;
        for (csv::CSVRow& row : reader) {
            col_no = 0;
            cout << "ID: " << row["col_name"] << endl;
            for (csv::CSVField& field : row) {
                cout << header[col_no]  << ": " << field.get<string>() << endl;
                col_no++;
            }
            break;
        }
    #endif

    DB* db = nullptr;

    // Open RocksDB database with options
    Options options;
    options.create_if_missing = true;
    options.IncreaseParallelism();
    options.OptimizeLevelStyleCompaction();

    // RocksDB only creates the last directory level, so make sure parents exist
    error_code ec;
    filesystem::create_directories(filesystem::path(db_path).parent_path(), ec);

    Status s = DB::Open(options, db_path, &db);
    if (!s.ok()) {
        cerr << "Failed to open RocksDB at " << db_path << ": " << s.ToString() << endl;
        return nullptr;
    }

    // Load CSV data into database using WriteBatch
    // Key format: "<id_value>_<column_name>", value: the column's data
    const size_t id_idx = [&]() {
        for (size_t i = 0; i < header.size(); i++) {
            if (header[i] == "id") return i;
        }
        return header.size();
    }();
    if (id_idx == header.size()) {
        cerr << "CSV has no 'id' column" << endl;
        delete db;
        return nullptr;
    }

    const size_t BATCH_ROWS = 1000;   // flush the batch every 1000 rows
    WriteBatch batch;
    size_t rows_in_batch = 0;

    for (csv::CSVRow& r : reader) {
        const string id_value = r[id_idx].get<string>();

        for (size_t i = 0; i < header.size() && i < r.size(); i++) {
            batch.Put(id_value + "_" + header[i], r[i].get<string>());
        }

        if (++rows_in_batch >= BATCH_ROWS) {
            s = db->Write(WriteOptions(), &batch);
            if (!s.ok()) {
                cerr << "WriteBatch failed: " << s.ToString() << endl;
                delete db;
                return nullptr;
            }
            batch.Clear();
            rows_in_batch = 0;
        }
    }

    // Write any remaining rows
    if (rows_in_batch > 0) {
        s = db->Write(WriteOptions(), &batch);
        if (!s.ok()) {
            cerr << "WriteBatch failed: " << s.ToString() << endl;
            delete db;
            return nullptr;
        }
    }

    return db;
}


// Function to perform a MultiGet operation
vector<string> multi_get(DB* db, const vector<string>& keys) {
    vector<string> values;

    // Implement MultiGet operation
    vector<Slice> key_slices;
    key_slices.reserve(keys.size());
    for (const string& k : keys) {
        key_slices.emplace_back(k);
    }

    // Results come back in the same order as the input keys.
    // Missing keys yield an empty string so positions stay aligned.
    db->MultiGet(ReadOptions(), key_slices, &values);
    values.resize(keys.size());

    // Only return the display_name of the subreddit(s)
    return values;
}

// Function to iterate over a range of keys and return the corresponding values
vector<string> iterate_over_range(DB* db, const string& start_key, const string& end_key) {
    vector<string> result;

    // Create iterator and iterate from start_key to end_key (end exclusive).
    // The upper bound slice must outlive the iterator.
    Slice upper_bound(end_key);
    ReadOptions read_options;
    read_options.iterate_upper_bound = &upper_bound;

    ROCKSDB_NAMESPACE::Iterator* it = db->NewIterator(read_options);

    // Filter results to only include keys ending with "_display_name"
    const string suffix = "_display_name";
    for (it->Seek(start_key); it->Valid(); it->Next()) {
        const string key = it->key().ToString();
        if (key.size() >= suffix.size() &&
            key.compare(key.size() - suffix.size(), suffix.size(), suffix) == 0) {
            result.push_back(it->value().ToString());
        }
    }

    delete it;

    // Only return the display_name of the subreddit(s)
    return result;
}

// Function to delete a particular comment from the kvs
Status delete_key(DB* db, const string& key) {
    Status s;

    // Delete the key from the database
    s = db->Delete(WriteOptions(), key);

    return s;
}
