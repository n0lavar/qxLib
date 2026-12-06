/**

    @file      singleton.inl
    @author    Khrapov
    @date      19.09.2025
    @copyright © Nick Khrapov, 2025. All right reserved.

**/

namespace qx
{

template<class T, class... dependencies_t>
    requires(std::is_base_of_v<base_singleton, dependencies_t> && ...)
T& singleton<T, dependencies_t...>::get_instance()
{
    static_assert(
        std::is_final_v<T>,
        "T must be final in order qx::singleton to be safely used with multiple inheritance");

    // the dependencies are created first, so they are destroyed later
    (dependencies_t::get_instance(), ...);

    struct holder
    {
        holder()
        {
            instance.init();
        }

        T instance;
    };

    static holder s_Holder;
    return s_Holder.instance;
}

template<class T, class... dependencies_t>
    requires(std::is_base_of_v<base_singleton, dependencies_t> && ...)
void singleton<T, dependencies_t...>::init()
{
}

} // namespace qx
