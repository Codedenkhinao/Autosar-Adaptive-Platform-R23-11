import os
import shutil
import json
import hashlib
from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.backends import default_backend
import base64

ALGO = "SHA-256"
SWCL_MANIFEST_JSON = 'SWCL_MANIFEST.json'
SWCL_MANIFEST_SIG = 'SWCL_MANIFEST.sig'
SWPKG_MANIFEST_JSON = 'SWPKG_MANIFEST.json'
SWPKG_MANIFEST_SIG = 'SWPKG_MANIFEST.sig'
PKGSIGNATURE_KEY = 'packagerSignature'
VENDORSIGNATURE_KEY = 'vendorSignature'
SHORTNAME_KEY = 'shortName'
ACTIONTYPE_KEY = 'actionType'
CLAIMED_FUNC_GRP = 'claimedFunctionGroup'
VERSION_KEY = 'version'

def sign_data(file_path, private_key_path):
    with open(private_key_path, 'rb') as key_file:
        private_key = serialization.load_pem_private_key(
            key_file.read(),
            password=None,
            backend=default_backend()
        )

    with open(file_path, "rb") as f:
        data = f.read()

    data_hash = hashlib.sha256(data).digest()
    signature = private_key.sign(data_hash)
    signature_b64 = base64.b64encode(signature).decode('utf-8')

    return signature_b64


def calculate_hash_hashlib(file_path):
    with open(file_path, 'rb') as file:
        return hashlib.sha256(file.read()).digest().hex().upper()


def set_key(d, key, value) :
    d[key] = value


def set_nested(d, keys, value):
    for key in keys[:-1]:
        d = d.setdefault(key, {})
    d[keys[-1]] = value


def calculate_hash(file_path, MANIFEST):
    key = ["files"] + file_path.split(os.sep)[1:]

    crc = calculate_hash_hashlib(file_path)

    with open(MANIFEST, 'r') as f:
        data = json.load(f)
    set_nested(data, key, crc)
    with open("temp.json", 'w') as f:
        json.dump(data, f, indent=2)
    if os.path.exists(MANIFEST):
        os.unlink(MANIFEST)

    os.rename("temp.json", MANIFEST)


def insert_hash(rootfolder, SWPKG_MANIFEST):
    old_cwd = os.getcwd()
    os.chdir(os.path.join(os.getcwd(), rootfolder))
    for root, _, files in os.walk(".", topdown=False):
        for file in files:
            file_path = os.path.join(root, file)
            calculate_hash(file_path ,SWPKG_MANIFEST)
    os.chdir(old_cwd)


def change_file_permissions(func, path, _):
    os.chmod(path, 0o777)
    func(path)


class SoftWarePackage:
    
    def __init__(self, args, log):
        if not args.vendor_crt:
            log.error("vendor certificate required [-vendor_crt]")

        if not args.packager_crt:
            log.error("packager certificate required [-packager_crt]")

        if not args.vendor_key:
            log.error("vendor key required [-vendor_key]")

        if not args.packager_key:
            log.error("packager certificate required [-packager_key]")

        if not args.pkg_ver:
            log.error("packager version required [-pkg_ver]")

        if not args.pkg_action:
            log.error("packager action type required [-pkg_action]")

        if not args.tpl_swpkg:
            log.error("Template SWPKG_MANIFEST.json required [-tpl_swpkg]")

        if not args.tpl_swcl:
            log.error("Template SWCL_MANIFEST.json required [-tpl_swcl]")
        
        if not args.swcl_name:
            log.error("SWCL name required [-swcl_name]")

        if not args.fg:
            log.error("Function group of application required [-fg]")

        self._template_swpkg_manifest = args.tpl_swpkg
        self._template_swcl_manifest = args.tpl_swcl
        self._vendor_crt = args.vendor_crt
        self._vendor_key = args.vendor_key
        self._packager_crt = args.packager_crt
        self._packager_key = args.packager_key
        self._PACKAGE_DIR = args.files[0]
        self._PACKAGE_NAME = self._PACKAGE_DIR.split(os.sep)[-1]
        self._SHORT_NAME = args.swcl_name
        self._PACKAGE_VERSION = args.pkg_ver
        self._ACTION_TYPE = args.pkg_action
        self._output_dir = args.output
        self._FUNC_GROUP = args.fg

        if not os.path.exists(self._vendor_crt):
            log.error("Required vendor certificate")

        if not os.path.exists(self._vendor_key):
            log.error("Required vendor private key")

        if not os.path.exists(self._packager_crt):
            log.error("Required package certificate")

        if not os.path.exists(self._packager_key):
            log.error("Required package private key")

        if (self._PACKAGE_NAME != ""):
            self._SWP_NAME = f"{self._PACKAGE_NAME}_{self._PACKAGE_VERSION.replace('.','_')}_{self._ACTION_TYPE}"
        else:
            self._SWP_NAME = f"{self._PACKAGE_DIR.split(os.sep)[-2]}_{self._PACKAGE_VERSION.replace('.','_')}_{self._ACTION_TYPE}"
    
    def _create_swpkg_manifest(self) :
        with open(self._template_swpkg_manifest, 'r') as f:
            data = json.load(f)

        set_key(data, SHORTNAME_KEY, self._SHORT_NAME)
        set_key(data, ACTIONTYPE_KEY, self._ACTION_TYPE)

        with open(SWPKG_MANIFEST_JSON, 'w') as f:
            json.dump(data, f, indent=2)

    def _create_swcl_manifest(self) :
        with open(self._template_swcl_manifest, 'r') as f:
            data = json.load(f)

        set_key(data, SHORTNAME_KEY, self._SHORT_NAME)
        set_key(data, VERSION_KEY, self._PACKAGE_VERSION)
        
        if (self._FUNC_GROUP == "None"):
            set_key(data, CLAIMED_FUNC_GRP, [])
        else:
            set_key(data, CLAIMED_FUNC_GRP, [self._FUNC_GROUP])

        with open(SWCL_MANIFEST_JSON, 'w') as f:
            json.dump(data, f, indent=2)        

    def _insert_hash_for_swcl(self) :

        SWCL_MANIFEST_DIR = os.path.join(os.getcwd(), SWCL_MANIFEST_JSON)

        insert_hash(f'{os.path.join(os.getcwd(), self._SWP_NAME)}', SWCL_MANIFEST_DIR)

        with open(self._vendor_crt, 'r') as f:
            vendor_crt_content = f.read().replace('\n', '')
            with open(SWCL_MANIFEST_JSON, 'r') as f:
                data = json.load(f)
                set_key(data, VENDORSIGNATURE_KEY, vendor_crt_content)
                with open(SWCL_MANIFEST_DIR, 'w') as outfile:
                    json.dump(data, outfile, indent=2)
        file_path = os.path.join(os.getcwd(), self._SWP_NAME, SWCL_MANIFEST_JSON)
        if os.path.exists(file_path):
            os.unlink(file_path)

        os.rename(SWCL_MANIFEST_DIR, file_path)

    def _sign_swcl(self):

        result = sign_data(f'{os.path.join(os.getcwd(), self._SWP_NAME)}/{SWCL_MANIFEST_JSON}',self._vendor_key)

        with open(f'{os.path.join(os.getcwd(), self._SWP_NAME)}/{SWCL_MANIFEST_SIG}', 'w') as outfile:
            outfile.write(result)

    def _insert_hash_for_swpkg(self): 

        SWPKG_MANIFEST_DIR = os.path.join(os.getcwd(), SWPKG_MANIFEST_JSON)
        insert_hash(f'{os.path.join(os.getcwd(), self._SWP_NAME)}', SWPKG_MANIFEST_DIR)

        with open(self._packager_crt, 'r') as f:
            packager_crt_content = f.read().replace('\n', '')
            with open(SWPKG_MANIFEST_JSON, 'r') as f:
                data = json.load(f)
                set_key(data, PKGSIGNATURE_KEY, packager_crt_content)
                with open(SWPKG_MANIFEST_DIR, 'w') as outfile:
                    json.dump(data, outfile, indent=2)
        file_path = os.path.join(os.getcwd(), self._SWP_NAME, SWPKG_MANIFEST_JSON)
        if os.path.exists(file_path):
            os.unlink(file_path)

        os.rename(SWPKG_MANIFEST_DIR, file_path)

    def _sign_swpkg(self) :

        result = sign_data(f'{os.path.join(os.getcwd(), self._SWP_NAME)}/{SWPKG_MANIFEST_JSON}',self._packager_key)
        with open(f'{os.path.join(os.getcwd(), self._SWP_NAME)}/{SWPKG_MANIFEST_SIG}', 'w') as outfile:
            outfile.write(result)
    


    def generate(self):
        
        self._create_swcl_manifest()
        self._create_swpkg_manifest()

        if os.path.exists(os.path.join(self._output_dir, f'{self._SWP_NAME}.zip')):
            os.remove(os.path.join(self._output_dir, f'{self._SWP_NAME}.zip'))
        if os.name == 'posix':  #Linux/Unix (Ubuntu)
            if os.path.exists(self._SWP_NAME):
                shutil.rmtree(self._SWP_NAME, onerror=change_file_permissions)
        elif os.name == 'nt':  #Windows
            if os.path.exists(self._SWP_NAME):
                shutil.rmtree(self._SWP_NAME, onexc=change_file_permissions)  # Windows not support onerror
        # if os.path.exists(f'{self._SWP_NAME}'):
        #     shutil.rmtree(f'{self._SWP_NAME}', onexc=change_file_permissions)


        des_package_dir = os.path.join(self._SWP_NAME, self._PACKAGE_NAME)

        os.makedirs(des_package_dir, exist_ok=True)

        shutil.copytree(self._PACKAGE_DIR, des_package_dir, dirs_exist_ok=True)

        self._insert_hash_for_swcl()

        self._sign_swcl()

        self._insert_hash_for_swpkg()

        self._sign_swpkg()

        shutil.make_archive(self._SWP_NAME,'zip', os.path.join(os.getcwd(), self._SWP_NAME))
        shutil.move(os.path.join(os.getcwd(), f'{self._SWP_NAME}.zip'), os.path.join(self._output_dir, f'{self._SWP_NAME}.zip'))
        if os.name == 'posix':  #Linux/Unix (Ubuntu)
            if os.path.exists(self._SWP_NAME):
                shutil.rmtree(self._SWP_NAME, onerror=change_file_permissions)
        elif os.name == 'nt':  # Windows
            if os.path.exists(self._SWP_NAME):
                shutil.rmtree(self._SWP_NAME, onexc=change_file_permissions)  # Windows not support onerror
        # shutil.rmtree(self._SWP_NAME, onexc=change_file_permissions)
