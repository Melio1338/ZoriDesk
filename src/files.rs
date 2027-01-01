//! Windows x64, synchronous enumeration on a ZoriDesk worker.
//! The caller owns the callback context and copies names before returning.
use std::ffi::c_void;
type Emit = unsafe extern "C" fn(*mut c_void, *const u16, usize, bool, u64) -> bool;
type Handle = *mut c_void;

#[repr(C)]
struct Entry {
    attributes: u32,
    times: [u32; 6],
    high: u32,
    low: u32,
    reserved: [u32; 2],
    name: [u16; 260],
    alternate: [u16; 14],
}
const _: () = assert!(std::mem::size_of::<Entry>() == 592);
#[link(name = "kernel32")]
extern "system" {
    fn FindFirstFileExW(
        path: *const u16,
        level: i32,
        data: *mut Entry,
        search: i32,
        filter: *const c_void,
        flags: u32,
    ) -> Handle;
    fn FindNextFileW(handle: Handle, data: *mut Entry) -> i32;
    fn FindClose(handle: Handle) -> i32;
    fn GetLastError() -> u32;
}
struct Search(Handle);
impl Drop for Search {
    fn drop(&mut self) {
        unsafe {
            FindClose(self.0);
        }
    }
}
/// # Safety
/// Caller keeps the UTF-16 path and callback context alive throughout.
/// The callback must not unwind or retain pointers into the find buffer.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn zori_list(
    path: *const u16,
    len: usize,
    ctx: *mut c_void,
    emit: Emit,
) -> i32 {
    if path.is_null() || len == 0 || len > 32764 {
        return 1;
    }
    let mut pattern = Vec::with_capacity(len + 3);
    pattern.extend_from_slice(std::slice::from_raw_parts(path, len));
    if pattern.last() != Some(&92) {
        pattern.push(92)
    }
    pattern.extend_from_slice(&[42, 0]);
    let mut entry: Entry = std::mem::zeroed();
    // FindExInfoBasic, FindExSearchNameMatch, FIND_FIRST_EX_LARGE_FETCH
    let h = FindFirstFileExW(pattern.as_ptr(), 1, &mut entry, 0, std::ptr::null(), 2);
    if h as isize == -1 {
        return if GetLastError() == 2 { 0 } else { 1 };
    }
    let guard = Search(h);
    let mut count = 0;
    loop {
        let n = entry
            .name
            .iter()
            .position(|v| *v == 0)
            .unwrap_or(entry.name.len());
        let name = &entry.name[..n];
        if entry.attributes & 6 == 0 && name != [46] && name != [46, 46] {
            if count == 20000 {
                return 2;
            }
            let size = ((entry.high as u64) << 32) | entry.low as u64;
            if !emit(ctx, name.as_ptr(), n, entry.attributes & 16 != 0, size) {
                break;
            }
            count += 1;
        }
        if FindNextFileW(guard.0, &mut entry) == 0 {
            return if GetLastError() == 18 { 0 } else { 1 };
        }
    }
    0
}
