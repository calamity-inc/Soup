<?php
require "vendor/u64_dyn.php";

class BitWriter
{
	public $bytes = "";
	public $buffer = 0;
	public $bit_idx = 0;
	public $bits_written = 0;

	protected function commitByte()
	{
		$this->bytes .= chr($this->buffer);
		$this->buffer = 0;
		$this->bit_idx = 0;
	}

	public function finishByte()
	{
		if ($this->bit_idx != 0)
		{
			$this->commitByte();
		}
	}

	public function b($val)
	{
		$this->buffer |= ($val << $this->bit_idx);
		++$this->bits_written;
		if (++$this->bit_idx == 8)
		{
			$this->commitByte();
		}
	}
}

function compile_rasterfont($name)
{
	$sections = explode("--- ", file_get_contents("$name.txt"));
	assert(substr($sections[0], 0, 23) == "baseline_glyph_height: ");
	assert(count(explode("\n", rtrim($sections[0]))) == 1);
	$bin = pack("CC", /*format version*/ 0, substr($sections[0], 23));
	for ($i = 1; $i != count($sections); ++$i)
	{
		$bin .= pack_u64_dyn_bp(mb_ord($sections[$i]));
		assert(mb_substr($sections[$i], 1, 1, "UTF-8") == " ");
		assert(mb_substr($sections[$i], 2, 1, "UTF-8") == "(");
		$j = 3;
		$width = "";
		while (mb_substr($sections[$i], $j, 1, "UTF-8") != "x")
		{
			$width .= mb_substr($sections[$i], $j++, 1, "UTF-8");
		}
		++$j; // skip "x"
		$height = "";
		while (mb_substr($sections[$i], $j, 1, "UTF-8") != "," && mb_substr($sections[$i], $j, 1, "UTF-8") != ")")
		{
			$height .= mb_substr($sections[$i], $j++, 1, "UTF-8");
		}
		$y_offset = "";
		if (mb_substr($sections[$i], $j, 1, "UTF-8") == ",")
		{
			++$j; // skip ","
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == " ");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "y");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "_");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "o");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "f");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "f");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "s");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "e");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "t");
			assert(mb_substr($sections[$i], $j++, 1, "UTF-8") == "=");
			do
			{
				$y_offset .= mb_substr($sections[$i], $j++, 1, "UTF-8");
			}
			while (mb_substr($sections[$i], $j, 1, "UTF-8") != ")");
		}
		++$j; // skip ")"
		$bin .= pack("CCC", $width, $height, $y_offset ? $y_offset : 0);
		$bw = new BitWriter();
		while ($j != mb_strlen($sections[$i], "UTF-8"))
		{
			$c = mb_substr($sections[$i], $j++, 1, "UTF-8");
			if ($c == "#")
			{
				$bw->b(1);
			}
			else if ($c == " ")
			{
				$bw->b(0);
			}
			else
			{
				assert($c == "\n" || $c == "\r");
			}
		}
		assert($bw->bits_written == $width * $height);
		$bw->finishByte();
		$bin .= $bw->bytes;
	}
	//file_put_contents("$name.bin", $bin);
	$cpp = "static const unsigned char ".$name."_bin[] = {";
	for ($i = 0; $i != strlen($bin); ++$i)
	{
		$cpp .= ord(substr($bin, $i, 1)).",";
	}
	$cpp .= "};";
	//file_put_contents("$name.inc", $cpp);
	echo $cpp."\n";
}

compile_rasterfont("simple5");
compile_rasterfont("simple8");
