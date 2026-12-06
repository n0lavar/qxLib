/**

    @file      locale.inl
    @author    Khrapov
    @date      07.11.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/

namespace qx
{

namespace details
{

/**
    @brief Name of the default locale and the functions setting it in the binaries using qxLib
**/
struct locale_binaries
{
    std::mutex                         mutex;
    std::string                        sName = std::locale().name();
    std::vector<void (*)(const char*)> setters;
};

/**
    @brief  Get the name of the default locale and the functions setting it in the binaries
    @return - one per process if qxLib is shared, see QX_API
**/
QX_API inline locale_binaries& get_locale_binaries()
{
    static locale_binaries s_Binaries;
    return s_Binaries;
}

inline auto& get_locale_state()
{
    struct locale_state
    {
#if QX_STRING_USE_CRT_LOCALE
        struct crt_locale_deleter
        {
            void operator()(_locale_t localeValue) const noexcept
            {
                if (localeValue)
                    _free_locale(localeValue);
            }
        };

        using crt_locale_ptr = std::unique_ptr<std::remove_pointer_t<_locale_t>, crt_locale_deleter>;

        locale_state()
        {
            set(locale);
        }
#endif

        void set(const std::locale& value)
        {
#if QX_STRING_USE_CRT_LOCALE
            // On Windows, libc++ queries and switches the C locale for each character,
            // causing contention on the CRT locale lock. The default named locale can
            // instead use explicit CRT locale conversions without changing thread locale.
            // These convert single bytes, not UTF-8 sequences; behavior for every CRT
            // locale has not been verified. Explicit, custom and classic locales, or
            // failure to create the CRT locale, fall back to the C++ facet.
            const std::string sName = value.name();
            crt_locale_ptr    crtValue;
            if (sName != "*" && sName != "C")
                crtValue.reset(_create_locale(LC_CTYPE, sName.c_str()));
#endif
            locale = value;
            facet  = &std::use_facet<std::ctype<wchar_t>>(locale);
#if QX_STRING_USE_CRT_LOCALE
            crtLocale = std::move(crtValue);
#endif
        }

        std::locale                locale = std::locale();
        const std::ctype<wchar_t>* facet  = &std::use_facet<std::ctype<wchar_t>>(locale);
#if QX_STRING_USE_CRT_LOCALE
        crt_locale_ptr crtLocale;
#endif
    };

    static locale_state s_State;
    return s_State;
}

/**
    @brief Set the default locale of this binary
    @param pszName - name of the locale
**/
inline void set_binary_locale(const char* pszName)
{
    get_locale_state().set(std::locale(pszName));
}

/**
    @brief Registers the binary while it's loaded, so its locale follows set_locale of the other binaries
**/
struct locale_binary_registration
{
    locale_binary_registration()
    {
        locale_binaries& binaries = get_locale_binaries();
        std::lock_guard  lock(binaries.mutex);
        binaries.setters.push_back(&set_binary_locale);
        set_binary_locale(binaries.sName.c_str());
    }

    ~locale_binary_registration()
    {
        locale_binaries& binaries = get_locale_binaries();
        std::lock_guard  lock(binaries.mutex);
        std::erase(binaries.setters, &set_binary_locale);
    }
};

// one in each binary: set_binary_locale is inline, so each binary has its own
inline const locale_binary_registration g_LocaleBinaryRegistration;

} // namespace details

inline void set_locale(const std::locale& locale)
{
    const std::string sName = locale.name();
    if (sName == "*")
    {
        details::get_locale_state().set(locale);
        return;
    }

    details::locale_binaries& binaries = details::get_locale_binaries();
    std::lock_guard           lock(binaries.mutex);
    binaries.sName = sName;
    for (void (*pSet)(const char*) : binaries.setters)
        pSet(sName.c_str());
}

inline const std::locale& get_locale()
{
    return details::get_locale_state().locale;
}

inline const std::ctype<wchar_t>& get_locale_facet()
{
    return *details::get_locale_state().facet;
}

} // namespace qx
