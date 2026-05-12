#define OOF_IMPL
#include "../oof.h"

// Under -O2, the narrow-string write_sequence_into_string specializations get
// inlined away inside impl_fun() and disappear from the object file.
// These explicit instantiation definitions force them to be emitted.

#define INST_SEQ(seq) \
    template void oof::write_sequence_into_string<std::string,  seq>(std::string&,  const seq&); \
    template void oof::write_sequence_into_string<std::wstring, seq>(std::wstring&, const seq&); \
    template oof::detail::extender<seq>::operator std::string()  const; \
    template oof::detail::extender<seq>::operator std::wstring() const;

INST_SEQ(oof::fg_rgb_color_sequence)
INST_SEQ(oof::fg_index_color_sequence)
INST_SEQ(oof::bg_index_color_sequence)
INST_SEQ(oof::bg_rgb_color_sequence)
INST_SEQ(oof::set_index_color_sequence)
INST_SEQ(oof::position_sequence)
INST_SEQ(oof::hposition_sequence)
INST_SEQ(oof::vposition_sequence)
INST_SEQ(oof::store_position_sequence)
INST_SEQ(oof::load_position_sequence)
INST_SEQ(oof::underline_sequence)
INST_SEQ(oof::bold_sequence)
INST_SEQ(oof::char_sequence)
INST_SEQ(oof::wchar_sequence)
INST_SEQ(oof::reset_sequence)
INST_SEQ(oof::clear_screen_sequence)
INST_SEQ(oof::cursor_visibility_sequence)
INST_SEQ(oof::move_left_sequence)
INST_SEQ(oof::move_right_sequence)
INST_SEQ(oof::move_up_sequence)
INST_SEQ(oof::move_down_sequence)

#undef INST_SEQ

// screen::clear() is defined after the template struct lines in oof.h,
// so the explicit class instantiation there doesn't cover it.
template void oof::screen<std::string>::clear();
template void oof::screen<std::wstring>::clear();
