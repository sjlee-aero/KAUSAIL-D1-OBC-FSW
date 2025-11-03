#!/bin/python3
import os
import pathlib

rootPath = str(pathlib.Path(__file__).absolute().parent.parent)

def check_if_pos_commented(text, searched_position):

    comm_active = False
    curr_pos = 0
    slash = False
    asterisk = False
    for c in text:
        if c == '/' and not asterisk:
            slash = True
        elif c == '*' and slash and not comm_active:
            comm_active = True
        elif c == '*':
            asterisk = True
        elif c == '/' and asterisk and comm_active:
            comm_active = False
        else:
            slash = False
            asterisk = False

        if curr_pos == searched_position:
            return comm_active
        curr_pos += 1
    return False

def find_ending_brace(text):
    left_braces = 0
    right_braces = 0
    position = 0
    for c in text:
        if c == '{':
            left_braces += 1
        elif c == '}':
            right_braces += 1
            if left_braces == right_braces and left_braces > 0:
                return position
        position += 1


def find_function(text, function_name):
    # note: have to add '(' because e.g. otherwise we cannot distinguish between function and function2
    all_occurences = [i for i in range(len(text)) if text.startswith(function_name+'(', i)]
    # take first that is not commented out
    iter = (e for e in all_occurences if not check_if_pos_commented(text, e))
    pos_start_fc = next(iter, None)
    if pos_start_fc is None:
        raise RuntimeError(f"Couldn't find valid function name: '{function_name}'")

    offset = pos_start_fc + len(function_name)
    pos_bracket = text[offset:].find('(')

    if pos_bracket == -1:
        raise RuntimeError(f"Couldn't find valid function name: '{function_name}'")

    # find return type of function - it is before and beggins with /n
    pos_start_full_fc = text[:pos_start_fc].rfind('\n')+1
    if pos_start_full_fc == 0:
        raise RuntimeError(f"Couldn't find return type of function: '{function_name}'")
    offset += pos_bracket
    pos_end_fc = find_ending_brace(text[offset:])

    if pos_end_fc < pos_bracket:
        raise RuntimeError(f"Couldn't find ending bracket for function: '{function_name}'")

    pos_end_fc+=offset
    return pos_start_full_fc, pos_end_fc

def find_declaration(text, function_name):
    lines = text.splitlines()
    line_no = 1
    for line in lines:
        if function_name in line:
            print(f"Found declaration on line {line_no}")
            return line
        line_no += 1
    return ""

def function_override(orig_file, function_name, override_file):
    print("-------- function overriding --------")
    print("---- "+function_name+" ----")

    with open(orig_file, 'r', newline='') as file:
        orig_content = file.read()
    pos_start_fc, pos_end_fc = find_function(orig_content, function_name)

    print(f"Found function! Starting at: {pos_start_fc} ending: {pos_end_fc} in {orig_file}")

    with open(override_file, 'r', newline='') as file:
        override_content = file.read()

    pos_ovrr_start_fc, pos_ovrr_end_fc = find_function(override_content, function_name)

    print(f"Found override function! Starting at: {pos_ovrr_start_fc} ending: {pos_ovrr_end_fc} in {override_file}")

    modif_content = (orig_content[:pos_start_fc] +
                     override_content[pos_ovrr_start_fc:pos_ovrr_end_fc] + orig_content[pos_end_fc:])
    with open(orig_file, 'w', newline='') as file:
        file.write(modif_content)

# append_file - csm file containing source text
# orig_file - c file in which will be new text appended
def function_append(orig_file, function_name, append_file, line):
    print("-------- function appending --------")
    print("---- "+function_name+" ----")

    with open(orig_file, 'r', newline='') as file:
        orig_content = file.read()

    with open(append_file, 'r', newline='') as file:
        override_content = file.read()

    pos_ovrr_start_fc, pos_ovrr_end_fc = find_function(override_content, function_name)

    print(f"Found function that will be appended! Starting at: {pos_ovrr_start_fc} ending: {pos_ovrr_end_fc} in {append_file}")

    if str(line) == "end":
        modif_content = (orig_content+
                         override_content[pos_ovrr_start_fc:pos_ovrr_end_fc+1])
    else:
        line_no = int(line)
        modif_content = (orig_content[:line_no] +
                         override_content[pos_ovrr_start_fc:pos_ovrr_end_fc] + orig_content[line_no:])

    with open(orig_file, 'w', newline='') as file:
        file.write(modif_content)

def declaration_append(orig_file, function_name, append_file, line):
    print("-------- declaration appending --------")
    print("---- "+function_name+" ----")
    with open(orig_file, 'r', newline='\n') as file:
        orig_content = file.read()
    with open(append_file, 'r', newline='\n') as file:
        append_content = file.read()
    line_with_declaration = find_declaration(append_content, function_name)

    content_lines = orig_content.splitlines()

    line_no = int(line)
    content_lines = content_lines[:line_no]+["",line_with_declaration,""]+content_lines[line_no:]

    with open(orig_file, 'w', newline='\n') as file:
        file.write("\n".join(content_lines))

def replace_text(filename, orig_text, new_text):
    print(f"Replacing text {orig_text} with {new_text}")
    with open(filename, 'r', newline='\n') as file:
        content = file.read()

    content = content.replace(orig_text, new_text)

    with open(filename, 'w', newline='\n') as file:
        file.write((content))

def add_text(filename, line_number, new_text):
    print(f"adding text {new_text} to to file {filename} and line n.{line_number}")
    with open(filename, 'r', newline='\n') as file:
        content = file.read()


    #content = content.replace(orig_text, new_text)
    line_num_act = 0
    res = []
    for line in content.split('\n'):
        res += [line]
        line_num_act += 1
        if line_number == line_num_act:
            res += [new_text]
            print(f"ADDING TEXT!{line_number}")

    with open(filename, 'w', newline='\n') as file:
        file.write("\n".join(res))

def parse_cfg_line(line):
    parts = line.split(":")
    if parts is not None and len(parts) > 0:
        if parts[0] == 'FUNCTION_OVERRIDE':
            orig_file = parts[1].strip()
            function_name = parts[2].strip()

            override_file = orig_file.replace(".c", ".csm")

            function_override(pathlib.Path(rootPath+orig_file).absolute(), function_name, pathlib.Path(rootPath+override_file).absolute())

            print(f"Will override function '{function_name}' at {orig_file} by function in '{override_file}'")
        elif parts[0] == 'FUNCTION_APPEND':
            orig_file = parts[1].strip()
            line = parts[2].strip() # could be line number or "end"
            function_name = parts[3].strip()

            append_file = orig_file.replace(".c", ".csm")
            function_append(pathlib.Path(rootPath+orig_file).absolute(), function_name, pathlib.Path(rootPath+append_file).absolute(), line)
        elif parts[0] == 'DECLARATION_APPEND':
            orig_file = parts[1].strip()
            line = parts[2].strip() # could be line number or "end"
            function_name = parts[3].strip()

            append_file = orig_file.replace(".h", ".hsm")
            declaration_append(pathlib.Path(rootPath+orig_file).absolute(), function_name, pathlib.Path(rootPath+append_file).absolute(), line)
        elif parts[0] == 'REPLACE_TEXT':
            file = parts[1].strip()
            orig_text = parts[2].strip()
            new_text = parts[3].strip()

            replace_text(pathlib.Path(rootPath+file).absolute(), orig_text, new_text)
        elif parts[0] == 'ADD_TEXT':
            file = parts[1].strip()
            line = parts[2].strip()
            new_text = parts[3].strip()

            add_text(pathlib.Path(rootPath+file).absolute(), int(line), new_text)
        else:   
            raise RuntimeError(f"Error in config file! Not defined operation '{parts[0]}'")
    else:
        raise RuntimeError(f"Error in config file! Bad format.")

print(f'Base script path is:{rootPath}')
with open('transfer_recipe.cfg', 'r') as config_file:
    for line in config_file.readlines():
        parse_cfg_line(line)
        print("SUCCESS!")

