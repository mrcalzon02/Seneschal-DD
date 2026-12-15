from dataclasses import replace
from .core import Observation, Decision

LEGAL = {'hamlet':('embark','rest'), 'combat':('attack','retreat'), 'loot':('collect',)}

class Simulator:
    """Deliberately tiny fixture, not a Darkest Dungeon mechanics emulator."""
    def __init__(self, initial=None):
        self.state = initial or Observation(0,'hamlet',100,20,0,0,LEGAL['hamlet'])
    def observe(self):
        return self.state
    def execute(self, action, expected_revision):
        s = self.state
        if s.revision != expected_revision or action not in s.legal:
            raise ValueError('Stale or illegal command')
        if action == 'embark':
            if s.gold < 10 or s.hp < 1:
                raise ValueError('Cannot embark')
            n = replace(s,phase='combat',gold=s.gold-10,enemy_hp=12)
        elif action == 'rest':
            if s.gold < 5:
                raise ValueError('Cannot rest')
            n = replace(s,hp=20,gold=s.gold-5)
        elif action == 'attack':
            enemy = max(0,s.enemy_hp-6)
            n = replace(s,enemy_hp=enemy,hp=max(0,s.hp-(3 if enemy else 0)),phase='combat' if enemy else 'loot')
        elif action == 'retreat':
            n = replace(s,phase='hamlet',enemy_hp=0)
        elif action == 'collect':
            n = replace(s,phase='hamlet',gold=s.gold+25,expeditions=s.expeditions+1)
        else:
            raise ValueError('Unknown command')
        self.state = replace(n,revision=s.revision+1,legal=LEGAL[n.phase])
        return self.state

class ReferencePolicy:
    """Rule-based test double. Does not yet use recalled experience."""
    def decide(self,s,recent,recalled):
        if s.phase == 'hamlet':
            if s.hp < 10:
                return Decision('rest','The party is depleted. Recovery precedes profit.','Restore health before embarking.')
            return Decision('embark','The estate can afford an expedition.','Enter the dungeon.')
        if s.phase == 'combat':
            if s.hp <= 3 and s.enemy_hp > 6:
                return Decision('retreat','Survival outweighs the immediate reward.','Return to the Hamlet.')
            return Decision('attack','The enemy remains a threat.','Resolve the encounter.')
        if s.phase == 'loot':
            return Decision('collect','The encounter is resolved.','Collect spoils and return.')
        raise ValueError('Unknown phase')
