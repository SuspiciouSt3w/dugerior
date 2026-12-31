#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Old name of dugerior_board.py. Kept so that existing agent settings, hooks and scripts keep working."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.realpath(__file__)))
import dugerior_board

if __name__ == "__main__":
    dugerior_board.main()
else:  # importers set attributes such as SURE on the module, so hand them the real one
    sys.modules[__name__] = dugerior_board
