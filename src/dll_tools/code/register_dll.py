#!/usr/bin/env python
# -*- coding: utf-8 -*-

"""Errors like "Build failed, file in use" when building DLL's can be annoying. 
This tool avoids these issues by first copying the DLL from the build location
and registering the DLL under a new name every time it is run.
"""

import argparse
import os
import subprocess
import platform
import filecmp
import glob
import re
import sys
import shutil

IS_WINDOWS=('Windows' == platform.system())

PROJECT_DIR_W="""C:\Users\gianni\Documents\Visual Studio 2015\Projects\ATLProjectTWO\x64"""
PROJECT_DIR_C="/cygdrive/c/users/gianni/Documents/Visual Studio 2015/Projects/ATLProjectTWO/x64"
PROJECT_DIR=PROJECT_DIR_W if IS_WINDOWS else PROJECT_DIR_C

DLL_NAME="ATLProjectTWO"
DLL_SUFFIX=".dll"
PDB_SUFFIX=".pdb"
NUMBER_FORMAT="-{num}"

DLL_W_NUM=os.path.join("{project_dir}", "{dll_name}")

DLL_W_ORIGIN=os.path.join("{project_dir}", "{origin}", "{dll_name}{suffix}")

ORIGIN=("Release", "Debug")

UNREGISTER_CMD=["regsvr32.exe", "/u", "/s"]
REGISTER_CMD=["regsvr32.exe", "/s"]


# Makes a cygwin path an absolute windows path.
def to_win_path(path):
  sys = platform.system()
  if sys[0:6] == 'CYGWIN':
    p = subprocess.Popen(["cygpath.exe", "-w", "-a", str(path)], stdout=subprocess.PIPE)
    conv_str =  p.stdout.readline()
    p.wait()
    if conv_str[-1] == '\n':
      conv_str = conv_str[:-1]
    return conv_str
  return os.path.abspath(path)

# Returns the modification time of a file or None if the file does not exist.
def mtime_noex(file_name):
  try:
    mtime = os.path.getmtime(file_name)
    return mtime
  except:
    return None

# Returns true if this process has admin privs.
def isadmin():
  p = subprocess.Popen(["net.exe", "session"], 
      stdout=subprocess.PIPE,
      stderr=subprocess.PIPE)
  p.wait()
  return p.returncode == 0

def run_regsvr(dll_path, do_register, dry_run=False):
  dll_win_path = to_win_path(dll_path)
  cmd = REGISTER_CMD if do_register else UNREGISTER_CMD
  args = cmd + [dll_win_path]
  if dry_run:
    sys.stderr.write('DryRun: regsvr args:%r\n' % (args,))
    return
  p = subprocess.Popen(args)
  status = p.wait()
  if status:
    msg = "register dll"  if do_register else  "unregister dll"
    sys.stderr.write("Warning: failed to %s, status=%d" % (msg, status))
  return status == 0

# Manages DLL register and unregister when the DLL can't be unloaded.
class ManageRegisterDll:
  """Registers a DLL if the """

  def __init__(self, project_dir, dll_name, keep_old=False, dry_run=True):
    self.project_dir = project_dir
    self.dll_name = dll_name
    self.keep_old = keep_old
    self.dry_run = dry_run

  def format_dll(self, fmtstr, **kwds):
    result = fmtstr.format(
        fmtstr,
        project_dir=self.project_dir,
        dll_name=self.dll_name, 
        **kwds)
    return result

  def make_origin_path(self, origin, suffix=DLL_SUFFIX):
    return self.format_dll(DLL_W_ORIGIN, origin=origin, suffix=suffix)

  # Comutes numbered path.  number can be substituted for a glob (*) operator.
  def make_num_path(self, number, transform=None, suffix=DLL_SUFFIX):
    pfx = self.format_dll(DLL_W_NUM)
    if transform:
      return transform(pfx) + str(number) + suffix
    return pfx + str(number) + suffix


  # Returns a tuple of the most recent dll file name and it's mtime
  def get_most_recent_dll(self):
    file_name = self.make_origin_path(ORIGIN[0])
    mtime = mtime_noex(file_name)
    for origin in ORIGIN[1:]:
      file_name_next = self.make_origin_path(origin)
      mtime_next = mtime_noex(file_name_next)
      if mtime_next > mtime:
        mtime = mtime_next
        file_name = file_name_next
    return file_name, mtime

  def remove(self, file):
    if self.dry_run:
      sys.stderr.write('DryRun: remove file: %s\n' % file)
      return
    # Remove may fail if the DLL is still in use.  We just do a best effort here.
    try:
      os.remove(file)
    except:
      pass

  # Finds the latest file in the registered DLL dir.
  def find_latest_file(self):
    glob_path = self.make_num_path(NUMBER_FORMAT.format(num='*'))
    re_path = self.make_num_path(NUMBER_FORMAT.format(num='([0-9]+)'), re.escape)
    re_obj = re.compile(re_path)
    file_name = None
    file_num = None
    for name in glob.glob(glob_path):
      match = re_obj.match(name)
      num = int(match.group(1))
      if num > file_num:
        if file_name and not self.keep_old:
          self.remove(file_name)
          # Also remove pdb
          pdb_file = self.make_num_path(NUMBER_FORMAT.format(num=num), suffix=PDB_SUFFIX)
          self.remove(pdb_file)
        file_num = num
        file_name = name
    return file_name, file_num

  def do_copy(self, src, dst):
    if self.dry_run:
      sys.stderr.write('DryRun copy :\n  src=%s\n  dst=%s\n' % (src, dst))
      return
    shutil.copy2(src, dst)

  def perform(self):
    new_file, new_mtime = self.get_most_recent_dll()
    if not new_file:
      sys.stderr.write("No new file found")
      return False

    old_file, num = self.find_latest_file()

    # Uregister old DLL
    if old_file:
      run_regsvr(old_file, do_register=False, dry_run=self.dry_run)

    # Copy files.
    new_pdb_file = os.path.splitext(new_file)[0] + PDB_SUFFIX

    new_num = NUMBER_FORMAT.format(num=(num + 1 if not num is None else 1))
    new_dest_dll_name = self.make_num_path(new_num)
    new_dest_pdb_name = self.make_num_path(new_num, suffix=PDB_SUFFIX)
    
    self.do_copy(new_file, new_dest_dll_name)
    self.do_copy(new_pdb_file, new_dest_pdb_name)

    return run_regsvr(new_dest_dll_name, do_register=True, dry_run=self.dry_run)


def main(argv):
  parser = argparse.ArgumentParser(description='Register newest DLL')

  parser.add_argument('--dll_name', type=str, nargs=1,
                      help='name of DLL being created (no extension)')

  parser.add_argument('--dll_dir', type=str, nargs=1,
                      help='Path to project DIR (above Debug and Release)')

  parser.add_argument('--keep_old', action='store_true', default=False,
                      help='Keep old registered files')
  parser.add_argument('--dry_run', action='store_true', default=False, 
                      help='Run verbosely but don\'t make changes.')

  args = parser.parse_args()

  manager = ManageRegisterDll(args.dll_dir[0], args.dll_name[0],
    keep_old=args.keep_old, 
    dry_run=args.dry_run)
  return 0 if manager.perform() else 1

def test():
  manager = ManageRegisterDll(PROJECT_DIR, DLL_NAME, keep_old=True, dry_run=True)
  manager.perform()

if __name__ == "__main__":
    exit(main(sys.argv))
