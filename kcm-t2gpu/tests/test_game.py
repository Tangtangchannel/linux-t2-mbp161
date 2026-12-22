import unittest
from unittest.mock import patch
import game

class GameLaunch(unittest.TestCase):
    @patch('game.transition')
    @patch('game.run')
    @patch('game.time.sleep')
    def test_cycle(self, sleep, run, change):
        change.return_value=True
        run.return_value=14
        self.assertEqual(game.launch(['game'],'D3cold'),14)
        self.assertEqual([x.args for x in change.call_args_list],[('on',),('off',)])
        sleep.assert_called_once_with(30)
    @patch('game.transition')
    @patch('game.run')
    def test_awake(self,run,change):
        run.return_value=0
        self.assertEqual(game.launch(['game'],'D0'),0)
        change.assert_not_called()
    @patch('game.transition',return_value=False)
    @patch('game.run')
    def test_decline(self,run,change):
        self.assertNotEqual(game.launch(['game'],'D3hot'),0)
        run.assert_not_called()

if __name__=='__main__': unittest.main()
