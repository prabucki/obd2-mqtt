#  This program is free software; you can use it, redistribute it
#  and / or modify it under the terms of the GNU General Public License
#  (GPL) as published by the Free Software Foundation; either version 3
#  of the License or (at your option) any later version.
#
#  This program is distributed in the hope that it will be useful, but
#   WITHOUT ANY WARRANTY; without even the implied warranty of
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#   GNU General Public License for more details.
#
#   You should have received a copy of the GNU General Public License
#   along with this program, in a file called gpl.txt or license.txt.
#   If not, write to the Free Software Foundation Inc.,
#   59 Temple Place - Suite 330, Boston, MA  02111-1307 USA
import os
import os.path
import platform
import re
from subprocess import run, CalledProcessError

Import("env")

# Install custom packages from the PyPi registry
env.Execute("$PYTHONEXE -m pip install intelhex")

def writeUIConfiguration(env):
    confJson = "./data/public/configuration.json"
    if os.path.exists(confJson):
        os.remove(confJson)


def isTool(name):
    cmd = "where" if platform.system() == "Windows" else "which"
    try:
        run([cmd, name])
        return True
    except:
        return False;


def buildUI():
    if isTool("npm"):
        print("Attempting to build UI...")
        try:
            if platform.system() == "Windows":
                print(run(["npm.cmd", "install"], check=True, capture_output=False, text=True).stdout)
                print(run(["npm.cmd", "run", "build"], check=True, capture_output=False, text=True).stdout)
            else:
                print(run(["npm", "install"], check=True, capture_output=False, text=True).stdout)
                print(run(["npm", "run", "build"], check=True, capture_output=False, text=True).stdout)
        except OSError as e:
            print("Encountered error OSError building UI:", e)
            if e.filename:
                print("Filename is", e.filename)
            print("WARNING: Failed to build UI package Using pre-built page.")
        except CalledProcessError as e:
            print(e.output)
            print("Encountered error CalledProcessError building UI:", e)
            print("WARNING: Failed to build UI package. Using pre-built page.")
        except Exception as e:
            print("Encountered error", type(e).__name__, "building UI:", e)
            print("WARNING: Failed to build UI package. Using pre-built page.")


def removeUIFiles(public_path):
    pattern = ".*(\\.js$|\\.txt(\\.gz)?$)"

    print("Remove not gzip files...")

    for root, dirs, files in os.walk(public_path):
        for file in filter(lambda x: re.match(pattern, x), files):
            print("..." + file)
            os.remove(os.path.join(root, file))


def gzipFile(file_path):
    """Gzip a file in place."""
    import gzip
    gz_path = file_path + ".gz"
    if not os.path.exists(gz_path):
        with open(file_path, 'rb') as f_in:
            with gzip.open(gz_path, 'wb') as f_out:
                f_out.writelines(f_in)
        os.remove(file_path)
        print("Gzipped: " + os.path.basename(file_path))


def fsBuild(source, target, env):
    buildUI()
    removeUIFiles("./data/public/")
    writeUIConfiguration(env)
    gzipFile("./data/public/index.html")


env.AddPreAction("$BUILD_DIR/littlefs.bin", fsBuild);
