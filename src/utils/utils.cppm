module;
//  Dependencies
#include <tiny_gltf_v3.h>
#include <fastgltf/types.hpp>

// C++ standard
#include <filesystem>
#include <chrono>
#include <thread>
#include <set>

export module utils;

using FilesVec = std::vector<std::filesystem::path>;

std::size_t get_next_type_id();

export namespace chrono = std::chrono;
export namespace Utils{
    void debug_printf(const char* fmt, ...);
    std::filesystem::path get_exe_dir();
    void set_process_name(const char* name);
    bool create_parent_path(std::filesystem::path const &file_path);
    std::uint8_t extract_bits(std::uint16_t number, std::uint8_t size, std::uint8_t pos);
    FilesVec list_dir_files(std::string const &_dir);
    int stoi_or_zero(std::string const &_string);
    bool load_model(tg3_model &_model, const char *_filename);
    bool load_asset(fastgltf::Asset &_asset, std::filesystem::path path);
    template <typename T>
    chrono::steady_clock::time_point yield_time(T _interval, chrono::steady_clock::time_point _last_time)
    {
        auto now = chrono::steady_clock::now();
        auto next = _last_time + _interval;
        if (now < next) {
            std::this_thread::sleep_until(next);
            return next;
        }
        // If we are late, resync to the latest time point, which is now
        return now;
    }
    template<typename T>
    std::size_t get_type_id()
    {
        static std::size_t type_id = get_next_type_id();
        return type_id;
    }
    template<typename... Ts>
    std::set<std::size_t> get_type_ids() {
        // We use an initializer list to call get_type_id for every type in the pack
        return { get_type_id<Ts>()... };
    }
    template <typename Type, typename Owner, typename MemberType>
    std::vector<MemberType> vec_to_vec_mem(std::vector<Type> const &_items, MemberType Owner::*_member) {
        std::vector<MemberType> member_values;
        member_values.reserve(_items.size());
        for (const auto& item : _items) {
            MemberType value = item.*_member;
            member_values.push_back(value);
        }
        return member_values;
    }
}